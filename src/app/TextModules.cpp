#include "TextModules.h"

#include "CodeCombiner.h"
#include "Paths.h"
#include "Shell.h"
#include "TextCleaner.h"

#include <QSaveFile>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QJsonArray>
#include <QNetworkReply>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>

// ---------------------------------------------------------------- clipboard

ClipboardModule::ClipboardModule(Desktop *desktop, QObject *parent) : Module("clipboard", parent), m_desktop(desktop)
{
    m_items = paths::readJson(paths::dataFile("clipboard.json")).array().toVariantList();
    for (QVariant &v : m_items) {
        QVariantMap m = v.toMap();
        m["id"] = m_nextId++;
        v = m;
    }
    connect(desktop, &Desktop::clipboardChanged, this, &ClipboardModule::onCopied);
}

QString ClipboardModule::line() const
{
    if (!watching())
        return tr_("Не следит за буфером");
    return m_items.isEmpty() ? tr_("Скопируйте что-нибудь") : tr_("В истории: %1", m_items.size());
}

void ClipboardModule::setWatching(bool on)
{
    remember("clipboard.watch", on);
    emit stateChanged();
}

void ClipboardModule::setAutoClean(bool on)
{
    remember("clipboard.autoClean", on);
    emit stateChanged();
}

void ClipboardModule::setKeep(bool on)
{
    remember("clipboard.keep", on);
    store();
    emit stateChanged();
}

int ClipboardModule::indexOf(int id) const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items[i].toMap()["id"].toInt() == id)
            return i;
    return -1;
}

void ClipboardModule::onCopied(const QString &raw)
{
    if (!watching() || raw.size() > 2000000)
        return;
    QString text = raw;
    bool cleaned = false;
    if (autoClean()) {
        const QString kind = textcleaner::guess(raw);
        if (kind != "light") {
            text = textcleaner::clean(raw, textcleaner::preset(kind));
            cleaned = text != raw;
            if (cleaned) {
                m_desktop->setClipboard(text);
                say(Journal::Good, kind == "pdf" ? tr_("Склеил строки из PDF") : tr_("Подготовил команду для терминала"));
            }
        }
    }
    for (int i = 0; i < m_items.size(); ++i) {
        const QVariantMap m = m_items[i].toMap();
        if (m["text"] == text) {
            if (!m["pinned"].toBool())
                m_items.move(i, 0);
            emit itemsChanged();
            return;
        }
    }
    static const QRegularExpression link(R"(^\s*(https?://|www\.)\S+\s*$)"), code(R"([{};]\s*$|^\s*(def|class|import|#include|const|let|function|return)\b)", QRegularExpression::MultilineOption);
    const bool secret = !combiner::findSecrets({}, text).isEmpty();
    const QString kind = secret ? "secret" : link.match(text).hasMatch() ? "link" : code.match(text).hasMatch() ? "code" : "text";
    m_items.prepend(QVariantMap{{"id", m_nextId++}, {"text", text}, {"at", QDateTime::currentDateTime().toString(Qt::ISODate)}, {"kind", kind}, {"pinned", false}, {"cleaned", cleaned}});
    for (qsizetype i = m_items.size() - 1; m_items.size() > 200 && i >= 0; --i)
        if (!m_items[i].toMap()["pinned"].toBool())
            m_items.removeAt(i);
    store();
    emit itemsChanged();
    emit stateChanged();
}

void ClipboardModule::store()
{
    QJsonArray out;
    for (const QVariant &v : std::as_const(m_items)) {
        const QVariantMap m = v.toMap();
        // Keys and passwords never go to the disk.
        if (m["kind"] != "secret" && (keep() || m["pinned"].toBool()))
            out.append(QJsonObject::fromVariantMap(m));
    }
    paths::writeJson(paths::dataFile("clipboard.json"), QJsonDocument(out));
    QFile::setPermissions(paths::dataFile("clipboard.json"), QFile::ReadOwner | QFile::WriteOwner);
}

QString ClipboardModule::fullText(int id) const
{
    const int i = indexOf(id);
    return i < 0 ? QString() : m_items[i].toMap()["text"].toString();
}

void ClipboardModule::copy(int id)
{
    copyText(fullText(id));
}

void ClipboardModule::copyText(const QString &text)
{
    if (text.isEmpty())
        return;
    m_desktop->setClipboard(text);
    emit toast(tr_("Скопировано"), 1);
}

static textcleaner::Options fromMap(const QVariantMap &m)
{
    textcleaner::Options o;
    o.joinLines = m["joinLines"].toBool();
    o.spaces = m.value("spaces", true).toBool();
    o.invisible = m.value("invisible", true).toBool();
    o.plainQuotes = m["plainQuotes"].toBool();
    o.dropPrompts = m["dropPrompts"].toBool();
    o.oneLine = m["oneLine"].toBool();
    return o;
}

QString ClipboardModule::preview(const QString &text, const QVariantMap &options) const
{
    return textcleaner::clean(text, fromMap(options));
}

QString ClipboardModule::guess(const QString &text) const
{
    return textcleaner::guess(text);
}

QVariantMap ClipboardModule::presetOptions(const QString &name) const
{
    const auto o = textcleaner::preset(name);
    return {{"joinLines", o.joinLines}, {"spaces", o.spaces}, {"invisible", o.invisible}, {"plainQuotes", o.plainQuotes}, {"dropPrompts", o.dropPrompts}, {"oneLine", o.oneLine}};
}

QString ClipboardModule::mergeText(const QVariantList &ids, const QString &separator) const
{
    QStringList parts;
    for (const QVariant &id : ids)
        if (const QString t = fullText(id.toInt()); !t.isEmpty())
            parts.append(t);
    return textcleaner::merge(parts, separator);
}

void ClipboardModule::remove(int id)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    m_items.removeAt(i);
    store();
    emit itemsChanged();
    emit stateChanged();
}

void ClipboardModule::pin(int id)
{
    const int i = indexOf(id);
    if (i < 0)
        return;
    QVariantMap m = m_items[i].toMap();
    m["pinned"] = !m["pinned"].toBool();
    m_items[i] = m;
    store();
    emit itemsChanged();
}

void ClipboardModule::clear()
{
    m_items.removeIf([](const QVariant &v) { return !v.toMap()["pinned"].toBool(); });
    store();
    emit itemsChanged();
    emit stateChanged();
}

void ClipboardModule::cleanNow()
{
    const QString raw = m_desktop->clipboard();
    const QString kind = textcleaner::guess(raw), text = textcleaner::clean(raw, textcleaner::preset(kind));
    if (text == raw) {
        emit toast(tr_("Текст уже чистый"), 1);
        return;
    }
    m_desktop->setClipboard(text);
    onCopied(text);
    say(Journal::Good, tr_("Буфер почищен, убрано символов: %1", raw.size() - text.size()));
    emit toast(tr_("Буфер почищен"), 1);
}

void ClipboardModule::mergeLast(int n)
{
    QStringList parts;
    for (int i = std::min(n, int(m_items.size())) - 1; i >= 0; --i)
        parts.append(m_items[i].toMap()["text"].toString());
    if (parts.size() < 2) {
        emit toast(tr_("Склеивать пока нечего: нужно хотя бы две записи"), 2);
        return;
    }
    const QString text = textcleaner::merge(parts, "\n");
    m_desktop->setClipboard(text);
    onCopied(text);
    say(Journal::Good, tr_("Склеено записей: %1", parts.size()));
    emit toast(tr_("Склеено записей: %1", parts.size()), 1);
}

// ---------------------------------------------------------------- scratchpad

ScratchModule::ScratchModule(QObject *parent) : Module("scratch", parent), m_dir(paths::data() + "/notes")
{
    QDir().mkpath(m_dir);
    m_save.setSingleShot(true);
    m_save.setInterval(500);
    connect(&m_save, &QTimer::timeout, this, &ScratchModule::flush);
    const QVariantList all = notes();
    const QString last = setting("scratch.current").toString();
    if (QFileInfo::exists(file(last)) && !last.isEmpty())
        setCurrentId(last);
    else if (!all.isEmpty())
        setCurrentId(all[0].toMap()["id"].toString());
    else
        create();
}

QString ScratchModule::file(const QString &id) const
{
    return m_dir + "/" + QString(id).remove('/') + ".md";
}

QString ScratchModule::line() const
{
    const QString first = m_text.trimmed().section('\n', 0, 0);
    return first.isEmpty() ? tr_("Пустая заметка") : first.left(60);
}

QVariantList ScratchModule::notes() const
{
    QVariantList l;
    for (const QFileInfo &f : QDir(m_dir).entryInfoList({"*.md"}, QDir::Files, QDir::Time)) {
        QFile file(f.absoluteFilePath());
        const QString text = f.completeBaseName() == m_id ? m_text : file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.read(400)) : QString();
        QString title = text.trimmed().section('\n', 0, 0).left(48);
        while (title.startsWith('#') || title.startsWith(' '))
            title.remove(0, 1);
        l.append(QVariantMap{{"id", f.completeBaseName()}, {"title", title.isEmpty() ? tr_("Без названия") : title}, {"at", f.lastModified().toString(Qt::ISODate)}});
    }
    return l;
}

void ScratchModule::setCurrentId(const QString &id)
{
    if (id == m_id)
        return;
    flush();
    QFile f(file(id));
    if (!f.open(QIODevice::ReadOnly))
        return;
    m_id = id;
    m_text = QString::fromUtf8(f.readAll());
    remember("scratch.current", id);
    emit currentChanged();
    emit textChanged();
    emit stateChanged();
}

void ScratchModule::setText(const QString &text)
{
    if (text == m_text)
        return;
    m_text = text;
    m_save.start();
    emit textChanged();
}

void ScratchModule::flush()
{
    if (m_id.isEmpty())
        return;
    m_save.stop();
    QFile old(file(m_id));
    if (old.open(QIODevice::ReadOnly) && old.readAll() == m_text.toUtf8())
        return;
    old.close();
    QSaveFile f(file(m_id));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(m_text.toUtf8());
        f.commit();
    }
    emit notesChanged();
    emit stateChanged();
}

QString ScratchModule::create(const QString &text)
{
    flush();
    QString id = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    while (QFileInfo::exists(file(id)))
        id += "x";
    QFile f(file(id));
    if (f.open(QIODevice::WriteOnly))
        f.write(text.toUtf8());
    f.close();
    setCurrentId(id);
    emit notesChanged();
    return id;
}

void ScratchModule::remove(const QString &id)
{
    if (id == m_id)
        m_id.clear();
    QFile::remove(file(id));
    const QVariantList left = notes();
    if (m_id.isEmpty()) {
        if (left.isEmpty())
            create();
        else
            setCurrentId(left[0].toMap()["id"].toString());
    }
    emit notesChanged();
}

void ScratchModule::append(const QString &text, const QString &title)
{
    QString add = text.trimmed();
    if (!title.isEmpty())
        add = "## " + title + "\n\n" + add;
    setText(m_text.trimmed().isEmpty() ? add + "\n" : m_text.trimmed() + "\n\n" + add + "\n");
    flush();
}

void ScratchModule::setGlass(double v)
{
    remember("scratch.glass", qBound(0.3, v, 1.0));
    emit lookChanged();
}

void ScratchModule::setFontSize(int v)
{
    remember("scratch.font", qBound(10, v, 32));
    emit lookChanged();
}

// ---------------------------------------------------------------- calculator

CalcModule::CalcModule(Desktop *desktop, QNetworkAccessManager *net, QObject *parent) : Module("calc", parent), m_desktop(desktop), m_net(net)
{
    m_history = setting("calc.history").toList();
    QFile cached(paths::cache() + "/rates.json");
    if (cached.open(QIODevice::ReadOnly))
        applyRates(cached.readAll());
    auto *daily = new QTimer(this);
    daily->setInterval(3 * 3600 * 1000);
    connect(daily, &QTimer::timeout, this, &CalcModule::updateRates);
    daily->start();
    QTimer::singleShot(1500, this, &CalcModule::updateRates);
}

QString CalcModule::line() const
{
    if (!m_history.isEmpty()) {
        const QVariantMap m = m_history[0].toMap();
        return m["in"].toString() + " = " + m["out"].toString();
    }
    return m_calc.hasRates() ? tr_("Курс на %1", m_shown["date"].toString()) : tr_("Считает, но без курсов валют");
}

bool CalcModule::applyRates(const QByteArray &json)
{
    // National Bank of Ukraine: [{"cc":"USD","rate":45.13,"exchangedate":"23.12.2026"}, ...]
    QHash<QString, double> rates;
    QString date;
    for (const auto &v : QJsonDocument::fromJson(json).array()) {
        const QJsonObject o = v.toObject();
        if (const double r = o["rate"].toDouble(); r > 0)
            rates[o["cc"].toString()] = r;
        date = o["exchangedate"].toString();
    }
    if (rates.size() < 3)
        return false;
    m_calc.setRates(rates, QDate::fromString(date, "dd.MM.yyyy"), tr_("НБУ"));
    m_shown = {{"date", date}, {"USD", rates.value("USD")}, {"EUR", rates.value("EUR")}, {"PLN", rates.value("PLN")}, {"GBP", rates.value("GBP")}, {"count", rates.size()}};
    emit stateChanged();
    return true;
}

void CalcModule::updateRates()
{
    const QUrl url(qEnvironmentVariable("UWM_RATES_URL", "https://bank.gov.ua/NBUStatService/v1/statdirectory/exchange?json"));
    QNetworkRequest request(url);
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QByteArray body = reply->readAll();
        if (reply->error() != QNetworkReply::NoError || !applyRates(body))
            return;  // the cached rates stay, their date is always visible
        QFile f(paths::cache() + "/rates.json");
        if (f.open(QIODevice::WriteOnly))
            f.write(body);
    });
}

QVariantMap CalcModule::evaluate(const QString &text) const
{
    if (text.trimmed().isEmpty())
        return {};
    const CalcResult r = m_calc.eval(text);
    return {{"ok", r.ok}, {"text", r.text}, {"detail", r.detail}, {"kind", r.kind}, {"error", r.error}};
}

void CalcModule::put(const QString &in, const QString &out)
{
    m_history.removeIf([&in](const QVariant &v) { return v.toMap()["in"] == in; });
    m_history.prepend(QVariantMap{{"in", in}, {"out", out}, {"at", QDateTime::currentDateTime().toString(Qt::ISODate)}});
    while (m_history.size() > 50)
        m_history.removeLast();
    remember("calc.history", m_history);
    emit historyChanged();
    emit stateChanged();
}

void CalcModule::replaceSelection()
{
    m_desktop->selectedText([this](const QString &picked) {
        const QString in = picked.trimmed();
        const CalcResult r = m_calc.eval(in);
        if (!r.ok) {
            emit flash(in.left(60), r.error, false);
            return;
        }
        put(in, r.text);
        const QString before = m_desktop->clipboard();
        m_desktop->setClipboard(r.text);
        const bool pasted = Desktop::sendKeys("ctrl+v");
        if (pasted)
            QTimer::singleShot(500, this, [this, before] { m_desktop->setClipboard(before); });
        say(Journal::Good, in + " = " + r.text);
        emit flash(in, pasted ? r.text : r.text + "  " + tr_("(в буфере, нажмите Ctrl+V)"), true);
    });
}

// ---------------------------------------------------------------- dev hud

static QString bundledScript(const QString &name)
{
    for (const QString &dir : {QCoreApplication::applicationDirPath() + "/scripts", QCoreApplication::applicationDirPath() + "/../share/uwm/scripts", QStringLiteral(UWM_SOURCE_DIR "/scripts")})
        if (QFileInfo::exists(dir + "/" + name))
            return QFileInfo(dir + "/" + name).canonicalFilePath();
    return {};
}

HudModule::HudModule(Desktop *desktop, QObject *parent) : Module("hud", parent), m_desktop(desktop)
{
    m_inspector.loadReference(":/data/reference.json");
}

QString HudModule::line() const
{
    return m_source.isEmpty() ? tr_("В справочнике %1 записей", m_inspector.referenceSize()) : m_source.simplified().left(60);
}

void HudModule::setOnline(bool on)
{
    remember("hud.online", on);
    emit stateChanged();
}

QString HudModule::script() const
{
    const QString own = setting("hud.script").toString();
    return own.isEmpty() ? bundledScript("devhud.py") : own;
}

void HudModule::setScript(const QString &path)
{
    remember("hud.script", path);
    emit stateChanged();
}

void HudModule::inspect(const QString &text)
{
    m_source = text.trimmed().left(4000);
    m_cards = m_inspector.inspect(m_source);
    emit cardsChanged();
    emit stateChanged();
    if (!m_source.isEmpty())
        askScript(m_source);
}

void HudModule::trigger()
{
    m_desktop->selectedText([this](const QString &t) {
        inspect(t);
        emit showRequested();
        if (!m_source.isEmpty())
            say(Journal::Info, tr_("Подсказка: %1", m_source.simplified().left(50)));
    });
}

void HudModule::askScript(const QString &text)
{
    const QString path = script();
    const QString python = shell::python();
    if (path.isEmpty() || python.isEmpty())
        return;
    const int run = ++m_run;
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p, run] {
        p->deleteLater();
        if (run != m_run)
            return;  // the person already asked about something else
        const QVariantList more = QJsonDocument::fromJson(p->readAllStandardOutput()).array().toVariantList();
        if (more.isEmpty())
            return;
        // "Nothing found" makes room for a real answer.
        if (m_cards.size() == 1 && m_cards[0].toMap()["kind"] == "text")
            m_cards.clear();
        m_cards += more;
        emit cardsChanged();
    });
    connect(p, &QProcess::errorOccurred, p, &QObject::deleteLater);
    QTimer::singleShot(12000, p, &QProcess::kill);
    p->start(python, {path, "--lang", I18n::instance().lang(), online() ? "--online" : "--offline"});
    p->write(text.toUtf8());
    p->closeWriteChannel();
    emit busyChanged();
}

// ---------------------------------------------------------------- ocr

// Language files that travel with the program, so that Russian and Ukrainian work
// where the system has only English. Empty when there are none.
static QStringList tessdata()
{
    const QString dir = QCoreApplication::applicationDirPath() + "/../share/uwm/tessdata";
    return QFile::exists(dir + "/eng.traineddata") ? QStringList{"--tessdata-dir", dir} : QStringList();
}

OcrModule::OcrModule(Desktop *desktop, ScratchModule *scratch, QObject *parent) : Module("ocr", parent), m_scratch(scratch), m_desktop(desktop)
{
    const QString tesseract = shell::tesseract();
    if (tesseract.isEmpty())
        return;
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p] {
        p->deleteLater();
        for (const QString &l : QString::fromUtf8(p->readAllStandardOutput()).split('\n', Qt::SkipEmptyParts).mid(1))
            if (l != "osd")
                m_languages.append(l.trimmed());
        emit stateChanged();
    });
    p->start(tesseract, tessdata() << "--list-langs");
}

QString OcrModule::line() const
{
    if (!available())
        return tr_("Нужна программа tesseract");
    if (m_count)
        return m_kind == "chat" ? tr_("Предложений найдено: %1", m_offers.size()) : tr_("Строк прочитано: %1", m_text.count('\n') + 1);
    return tr_("Языков: %1", m_languages.size());
}

void OcrModule::setLanguage(const QString &l)
{
    remember("ocr.lang", l);
    emit stateChanged();
}

void OcrModule::setToScratch(bool on)
{
    remember("ocr.toScratch", on);
    emit stateChanged();
}

void OcrModule::trigger()
{
    m_desktop->screenshot([this](const QImage &image) {
        if (image.isNull()) {
            emit toast(tr_("Система не дала снимок экрана. На Wayland нужна программа Spectacle."), 3);
            return;
        }
        m_screen = image;
        const QString path = paths::cache() + "/screen.bmp";
        image.save(path);
        emit selectRequested(QUrl::fromLocalFile(path).toString() + "?" + QString::number(QDateTime::currentMSecsSinceEpoch()));
    });
}

void OcrModule::crop(double x, double y, double w, double h)
{
    QFile::remove(paths::cache() + "/screen.bmp");
    const QRect r(qRound(x * m_screen.width()), qRound(y * m_screen.height()), qRound(w * m_screen.width()), qRound(h * m_screen.height()));
    if (r.width() < 8 || r.height() < 8)
        return;
    recognize(m_screen.copy(r));
    m_screen = {};
}

void OcrModule::openImage(const QString &path)
{
    QImageReader reader(path.startsWith("file:") ? QUrl(path).toLocalFile() : path);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull())
        emit toast(tr_("Картинка не открылась: %1", reader.errorString()), 3);
    else
        recognize(image);
}

QImage OcrModule::prepare(const QImage &source)
{
    QImage g = source.convertToFormat(QImage::Format_RGB32);
    const int k = g.height() < 1200 && g.width() < 1600 ? 3 : g.width() < 2600 ? 2 : 1;
    if (k > 1)
        g = g.scaled(g.size() * k, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    // The brightest channel keeps coloured nicknames as readable as white text.
    QImage out(g.size(), QImage::Format_Grayscale8);
    qint64 sum = 0;
    int lo = 255, hi = 0;
    for (int y = 0; y < g.height(); ++y) {
        const auto *in = reinterpret_cast<const QRgb *>(g.constScanLine(y));
        uchar *o = out.scanLine(y);
        for (int x = 0; x < g.width(); ++x) {
            o[x] = uchar(std::max({qRed(in[x]), qGreen(in[x]), qBlue(in[x])}));
            sum += o[x];
            lo = std::min(lo, int(o[x]));
            hi = std::max(hi, int(o[x]));
        }
    }
    const bool dark = sum / std::max<qint64>(1, qint64(g.width()) * g.height()) < 128;
    const int span = std::max(1, hi - lo);
    for (int y = 0; y < out.height(); ++y) {
        uchar *o = out.scanLine(y);
        for (int x = 0; x < out.width(); ++x) {
            const int v = (o[x] - lo) * 255 / span;
            o[x] = uchar(dark ? 255 - v : v);
        }
    }
    return out;
}

void OcrModule::recognize(const QImage &image)
{
    if (!available()) {
        emit toast(tr_("Поставьте tesseract: без него текст с картинки не прочитать"), 3);
        return;
    }
    setBusy(true);
    m_shot = paths::cache() + "/ocr.png";
    image.save(m_shot);
    m_shot = QUrl::fromLocalFile(m_shot).toString() + "?" + QString::number(QDateTime::currentMSecsSinceEpoch());
    auto *dir = new QTemporaryDir;
    prepare(image).save(dir->filePath("in.png"));
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p, dir](int code) {
        p->deleteLater();
        delete dir;
        setBusy(false);
        if (code != 0) {
            emit toast(tr_("Tesseract: %1", QString::fromUtf8(p->readAllStandardError()).trimmed().left(200)), 3);
            return;
        }
        ++m_count;
        parse(QString::fromUtf8(p->readAllStandardOutput()));
        if (toScratch() && !m_text.isEmpty())
            saveToScratch();
        say(m_text.isEmpty() ? Journal::Warn : Journal::Good,
            m_text.isEmpty() ? tr_("В этой части экрана текста не нашлось") : m_kind == "chat" ? tr_("С экрана прочитано предложений: %1", m_offers.size()) : tr_("С экрана прочитано строк: %1", m_text.count('\n') + 1));
    });
    // Its own threads only get in each other's way on small pictures.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("OMP_THREAD_LIMIT", "1");
    p->setProcessEnvironment(env);
    p->start(shell::tesseract(), tessdata() << dir->filePath("in.png") << "-" << "-l" << language() << "--psm" << "6");
}

void OcrModule::parse(const QString &raw)
{
    QStringList lines;
    for (const QString &l : raw.split('\n'))
        if (!l.trimmed().isEmpty())
            lines.append(l.trimmed());
    m_text = lines.join('\n');
    m_kind = trade::guessKind(m_text);
    m_offers = m_kind == "chat" ? trade::parseChat(m_text) : QList<trade::Offer>();
    emit resultChanged();
    emit stateChanged();
}

QVariantList OcrModule::offers() const
{
    QVariantList l;
    for (const auto &o : m_offers)
        l.append(QVariantMap{{"time", o.time}, {"nick", o.nick}, {"action", o.action}, {"item", o.item}, {"note", o.note}, {"price", o.price}, {"count", o.count}});
    return l;
}

QVariantList OcrModule::stats() const
{
    QVariantList l;
    for (const auto &s : trade::stats(m_offers))
        l.append(QVariantMap{{"item", s.item}, {"sells", s.sells}, {"buys", s.buys}, {"minSell", s.minSell}, {"maxBuy", s.maxBuy}, {"median", s.median}});
    return l;
}

QVariantList OcrModule::logLines() const
{
    QVariantList l;
    if (m_kind == "log")
        for (const auto &x : trade::parseLog(m_text))
            l.append(QVariantMap{{"time", x.time}, {"level", x.level}, {"text", x.text}});
    return l;
}

QString OcrModule::csv() const
{
    return trade::toCsv(m_offers);
}

void OcrModule::saveToScratch()
{
    const QString title = tr_("С экрана, %1", QDateTime::currentDateTime().toString("dd.MM HH:mm"));
    m_scratch->append(m_kind == "chat" ? trade::toNote(m_offers) : m_text, title);
}
