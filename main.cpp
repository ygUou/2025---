#include "mainwindow.h"

#include <QApplication>
#include<QStyleFactory>
#include <QTextCodec>

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
    QApplication a(argc, argv);
    //设置窗口风格为Windos，用于使窗口正常显示预设效果
    a.setStyle(QStyleFactory::create("windows"));
    //窗口初始化
    MainWindow w;
    //窗口显示
    w.show();
    return a.exec();

}
