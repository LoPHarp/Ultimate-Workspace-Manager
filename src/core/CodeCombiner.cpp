#include "CodeCombiner.h"

#include "I18n.h"
#include "Paths.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QMap>
#include <QRegularExpression>

namespace combiner {

bool ignoredDir(const QString &name)
{
    static const QStringList exact{".git", ".svn", ".hg", ".idea", ".vs", ".vscode", ".cache", ".venv", "venv", "env", "node_modules", "__pycache__",
                                   ".pytest_cache", ".mypy_cache", "build", "dist", "out", "target", "bin", "obj", ".next", ".gradle", "Pods", "vendor"};
    return exact.contains(name) || name.startsWith("cmake-build-") || name.startsWith("build-");
}

bool looksBinary(const QByteArray &head)
{
    return head.left(8000).contains('\0');
}

QString language(const QString &fileName)
{
    static const QHash<QString, QString> map{
        {"cpp", "cpp"}, {"cc", "cpp"}, {"cxx", "cpp"}, {"h", "cpp"}, {"hpp", "cpp"}, {"c", "c"}, {"py", "python"}, {"js", "javascript"},
        {"mjs", "javascript"}, {"jsx", "jsx"}, {"ts", "typescript"}, {"tsx", "tsx"}, {"qml", "qml"}, {"rs", "rust"}, {"go", "go"}, {"java", "java"},
        {"kt", "kotlin"}, {"cs", "csharp"}, {"php", "php"}, {"rb", "ruby"}, {"sh", "bash"}, {"bash", "bash"}, {"ps1", "powershell"}, {"sql", "sql"},
        {"html", "html"}, {"css", "css"}, {"scss", "scss"}, {"json", "json"}, {"yaml", "yaml"}, {"yml", "yaml"}, {"toml", "toml"}, {"xml", "xml"},
        {"md", "markdown"}, {"cmake", "cmake"}, {"lisp", "lisp"}, {"frag", "glsl"}, {"vert", "glsl"}};
    if (fileName == "CMakeLists.txt")
        return "cmake";
    if (fileName == "Dockerfile")
        return "dockerfile";
    return map.value(QFileInfo(fileName).suffix().toLower());
}

QStringList listFiles(const QString &root)
{
    QStringList out;
    QDir dir(root);
    for (const QFileInfo &info : dir.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name | QDir::DirsFirst)) {
        if (info.isSymLink())
            continue;
        if (info.isDir()) {
            if (!ignoredDir(info.fileName()))
                out += listFiles(info.absoluteFilePath());
        } else {
            out.append(info.absoluteFilePath());
        }
    }
    return out;
}

QList<Secret> findSecrets(const QString &path, const QString &text)
{
    struct Rule
    {
        const char *what;
        QRegularExpression re;
    };
    static const QList<Rule> rules{
        {"приватный ключ", QRegularExpression("-----BEGIN [A-Z ]*PRIVATE KEY-----")},
        {"ключ AWS", QRegularExpression(R"(\bAKIA[0-9A-Z]{16}\b)")},
        {"токен GitHub", QRegularExpression(R"(\bgh[pousr]_[A-Za-z0-9]{30,}\b)")},
        {"токен Telegram-бота", QRegularExpression(R"(\b\d{8,10}:[A-Za-z0-9_-]{35}\b)")},
        {"ключ нейросети", QRegularExpression(R"(\bsk-[A-Za-z0-9_-]{20,}\b)")},
        {"пароль в коде", QRegularExpression(R"((?i)\b(?:password|passwd|secret|api_?key|token)\b["']?\s*[:=]\s*["'][^"'\s]{6,}["'])")}};
    QList<Secret> out;
    int n = 0;
    for (const QString &line : text.split('\n')) {
        ++n;
        for (const Rule &rule : rules) {
            if (rule.re.match(line).hasMatch()) {
                out.append({path, n, tr_(rule.what)});
                break;
            }
        }
    }
    return out;
}

namespace {

void drawTree(const QStringList &paths, const QString &indent, QString &out)
{
    QMap<QString, QStringList> dirs;
    QStringList leafs;
    for (const QString &p : paths) {
        const qsizetype slash = p.indexOf('/');
        if (slash < 0)
            leafs.append(p);
        else
            dirs[p.left(slash)].append(p.mid(slash + 1));
    }
    const qsizetype total = dirs.size() + leafs.size();
    qsizetype i = 0;
    for (auto it = dirs.cbegin(); it != dirs.cend(); ++it) {
        const bool last = ++i == total;
        out += indent + (last ? "└── " : "├── ") + it.key() + "/\n";
        drawTree(it.value(), indent + (last ? "    " : "│   "), out);
    }
    for (const QString &leaf : std::as_const(leafs))
        out += indent + (++i == total ? "└── " : "├── ") + leaf + "\n";
}

}

Result combine(const QString &root, QStringList files, const Options &o)
{
    Result r;
    const QDir dir(root);
    files.removeDuplicates();
    std::sort(files.begin(), files.end());

    QString body;
    QStringList used;
    for (const QString &path : std::as_const(files)) {
        const QString rel = dir.relativeFilePath(path);
        QFile file(path);
        if (file.size() > o.maxFileBytes) {
            r.skipped.append({rel, tr_("слишком большой, %1", paths::humanSize(file.size()))});
            continue;
        }
        if (!file.open(QIODevice::ReadOnly)) {
            r.skipped.append({rel, tr_("нет доступа")});
            continue;
        }
        const QByteArray bytes = file.readAll();
        if (looksBinary(bytes)) {
            r.skipped.append({rel, tr_("не текст")});
            continue;
        }
        QString text = QString::fromUtf8(bytes);
        text.replace("\r\n", "\n");
        while (text.endsWith('\n'))
            text.chop(1);
        r.secrets += findSecrets(rel, text);

        QStringList lines = text.split('\n');
        if (o.dropBlank)
            lines.removeIf([](const QString &l) { return l.trimmed().isEmpty(); });
        r.lines += int(lines.size());
        if (o.lineNumbers) {
            const int width = int(QString::number(lines.size()).size());
            for (qsizetype i = 0; i < lines.size(); ++i)
                lines[i] = QString::number(i + 1).rightJustified(width) + " | " + lines[i];
        }
        text = lines.join('\n');
        if (o.fences) {
            // A file that has ``` inside needs a longer fence.
            QString fence = "```";
            while (text.contains(fence))
                fence += '`';
            body += "### " + rel + "\n" + fence + language(path) + "\n" + text + "\n" + fence + "\n\n";
        } else {
            body += "===== " + rel + " =====\n" + text + "\n\n";
        }
        used.append(rel);
    }

    if (o.tree && !used.isEmpty()) {
        QString tree = dir.dirName() + "/\n";
        drawTree(used, {}, tree);
        r.text = o.fences ? "```\n" + tree + "```\n\n" : tree + "\n";
    }
    r.text += body;
    r.text = r.text.trimmed();
    r.files = int(used.size());
    r.chars = r.text.size();
    r.tokens = qRound64(double(r.text.toUtf8().size()) / 3.6);
    return r;
}

}
