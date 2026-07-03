#include <QAplication>

#include <MainWindow.h>

int main(int argc, char* argv[])
{
	QAplication a(argc, argv);
	MainWindow w;
	w.show();
	return a.exec();
}