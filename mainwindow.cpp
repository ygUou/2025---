#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QtMath>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextEdit>
#include <QTextBrowser>
#include <QAction>
#include <QListWidget>
#include <QFile>
#include <QIODevice>
#include <QInputEvent>
#include <QDir>
#include <QtGlobal>
#include <QList>
#include <QDebug>
#include <QPushButton>
#include <QByteArray>
#include <QTextStream>
#include <QTemporaryFile>
#include <QTime>
#include <QPushButton>
#include <QBoxLayout>
#include <QFrame>
#include <QLineEdit>
#include <QSizePolicy>
#include <QLabel>
#include <QFormLayout>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QDateTime>
#include <QKeySequence>
#include <QScreen>

//MainWindow构造函数定义
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Camera_V2)
    , Project_Path("")
    , camera(nullptr)
    , calculator(nullptr)
{
    ui->setupUi(this);
    //设置Icon的大小，只有当Icon大小合适时才能正常显示
    ui->File_Viewer->setIconSize(QSize(20,20));
    //为File_Viewer安装事件处理器
    ui->File_Viewer->installEventFilter(this);
    //若不使用QStringLiteral函数就无法正常显示软件名
    setWindowTitle(QStringLiteral("多维光学信息溢油检测系统"));
    //连接信号与槽
    connect(ui->a_Create_a_Project,&QAction::triggered,this,&MainWindow::Create_a_Project);
    connect(ui->a_Open_a_Project,&QAction::triggered,this,&MainWindow::Open_a_Project);
    connect(ui->a_Import_All,&QAction::triggered,this,&MainWindow::Import_Button_Clicked);
    connect(ui->File_Viewer,&QListWidget::itemClicked,this,&MainWindow::Show_Image);
    connect(ui->a_Exam,&QAction::triggered,this,&MainWindow::Exam_Button_Clicked);
    connect(ui->a_Save_and_Quit,&QAction::triggered,this,&MainWindow::Quit_Button_Clicked);
    connect(this,&MainWindow::Call_Sweeper,this,&MainWindow::Sweeper);
    connect(this,&MainWindow::Current_Item_Been_Changed,this,&MainWindow::Show_Image);
    //连接相机部分信号与槽
    connect(ui->Connect,&QPushButton::clicked,this,&MainWindow::Connect_Camera_Button_Clicked);
    connect(ui->Sampling,&QPushButton::clicked,this,&MainWindow::Sampling_Button_Clicked);
    connect(ui->Pick_Frame,&QPushButton::clicked,this,&MainWindow::Pick_Button_Clicked);
    connect(ui->Stop_Sampling,&QPushButton::clicked,this,&MainWindow::End_Button_Clicked);
    connect(ui->Disconnect,&QPushButton::clicked,this,&MainWindow::Quit_Camera_Button_Clicked);
    //刷新相机界面（相机界面初始化）
    Refresher();
    //
    // 获取当前屏幕分辨率
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int screenWidth = screenGeometry.width();
    int screenHeight = screenGeometry.height();
    // 按比例计算窗口大小（占屏幕的 90%）
    double scale = 0.9;
    int windowWidth = static_cast<int>(screenWidth * scale);
    int windowHeight = static_cast<int>(screenHeight * scale*0.9);
    //窗口大小调整
    this->setFixedSize(windowWidth,windowHeight);
    this->move((screenWidth - windowWidth) / 2, (screenHeight - windowHeight) / 2);
    //相机图片界面调整
    ui->Stream_1->setFixedSize(windowWidth*0.4,windowHeight*0.6);
    ui->Stream_2->setFixedSize(windowWidth*0.4,windowHeight*0.6);
    ui->Stream_3->setFixedSize(windowWidth*0.4,windowHeight*0.6);
    ui->Stream_4->setFixedSize(windowWidth*0.4,windowHeight*0.6);
    ui->Mstream_1->setFixedSize(windowWidth*0.08,windowHeight*0.12);
    ui->Mstream_2->setFixedSize(windowWidth*0.08,windowHeight*0.12);
    ui->Mstream_3->setFixedSize(windowWidth*0.08,windowHeight*0.12);
    ui->Mstream_4->setFixedSize(windowWidth*0.08,windowHeight*0.12);
    ui->Stream_1->setScaledContents(true);
    ui->Stream_2->setScaledContents(true);
    ui->Stream_3->setScaledContents(true);
    ui->Stream_4->setScaledContents(true);
    ui->Mstream_1->setScaledContents(true);
    ui->Mstream_2->setScaledContents(true);
    ui->Mstream_3->setScaledContents(true);
    ui->Mstream_4->setScaledContents(true);
    //新线程
    calculator = new Calculate_4Images;
    calculator->moveToThread(&Calculate_Thread);
    connect(this,&MainWindow::Call_Calculator,calculator,&Calculate_4Images::Start);
    connect(calculator,&Calculate_4Images::Finish,this,&MainWindow::Show_Calculated_Image);
    connect(&Calculate_Thread, &QThread::finished, calculator, &QObject::deleteLater);
    Calculate_Thread.start();

}

//MainWindow析构函数定义
MainWindow::~MainWindow()
{
    //释放ui指针所指向的内存资源
    delete ui;
    //释放线程资源
    if (Calculate_Thread.isRunning())
    {
        Calculate_Thread.quit();
        Calculate_Thread.wait();
    }

}

//定义事件过滤器，用于监听并处理delete与backspace按键按下事件
bool MainWindow::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == ui->File_Viewer)
    {
        if (ev->type() == QEvent::KeyPress)
        {
            QKeyEvent *keyEvent = static_cast<QKeyEvent*>(ev);
            if(keyEvent->matches(QKeySequence::Delete)||keyEvent->matches(QKeySequence::Backspace))
            {
                Delete_an_Image(ui->File_Viewer->currentItem());
                return true;
            }

        }
    }
    return QMainWindow::eventFilter(obj, ev);
}

//项目创建函数定义
void MainWindow::Create_a_Project()
{
    //先判断当前是否有项目正处于打开状态（通过Project_Path是否存有非空项目路径的方式）
    //若有项目正处于打开状态，先进行当前项目的收尾工作，若无，则跳过
    if(!Project_Path.isEmpty())
    {
       emit Call_Sweeper();
    }
    //获取用户输入的项目路径，并存入Project_Path
    Project_Path = QFileDialog::getExistingDirectory(this, tr("Open Directory"),
                                                      "/home",
                                                      QFileDialog::ShowDirsOnly
                                                      | QFileDialog::DontResolveSymlinks);
    //判断用户输入的项目路径是否成功存入Project_Path
    //若失败，将异常信息显示在消息栏中
    if(Project_Path.isEmpty())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到待创建项目路径\n"));
    }
    //若成功，根据Project_Path中的项目路径创建项目
    else
    {
        //定义QDir对象，为创建项目文件夹做准备
        QDir Project_Dir;
        //设置项目文件夹路径New_Project_Path为Project_Path+\proJ
        QString New_Project_Path = Project_Path.append(QDir::separator()+QLatin1String("proJ"));
        //以New_Project_Path中存放的路径创建项目文件夹
        //若成功，则准备创建子目录prE和prO
        if(Project_Dir.mkdir(New_Project_Path))
        {
            ui->Command_Block->insertPlainText(QStringLiteral("项目创建成功\n"));
            //创建状态文件Image_Status.txt，用于保存图像处理状态
            if(Create_a_Statue_Txt(New_Project_Path))
            {
                //创建子目录prE，用于存放待处理原始图像
                //若成功，则准备创建子目录prO
                New_Project_Path.append(QDir::separator()+QLatin1String("prE"));
                if(Create_a_Folder(New_Project_Path))
                {
                    //创建子目录prO，用于存放处理完成后图像
                    New_Project_Path.replace(QLatin1String("prE"),QLatin1String("prO"));
                    if(Create_a_Folder(New_Project_Path))
                    {
                        //创建子目录I，用于存放I0,I45,I90,I135图像
                        New_Project_Path.replace(QLatin1String("prO"),QLatin1String("I"));
                        if(Create_a_Folder(New_Project_Path))
                        {
                            if(
                               Create_a_Folder(New_Project_Path.append(QDir::separator()+QLatin1String("I0"))) &&
                               Create_a_Folder(New_Project_Path.replace(QLatin1String("I0"),QLatin1String("I45"))) &&
                               Create_a_Folder(New_Project_Path.replace(QLatin1String("I45"),QLatin1String("I90"))) &&
                               Create_a_Folder(New_Project_Path.replace(QLatin1String("I90"),QLatin1String("I135")))
                              )
                            //若成功，则项目创建完成，将项目路径显示在当前项目框中
                            ui->Command_Block->insertPlainText(QStringLiteral("项目创建完成\n"));
                            //将项目名显示在当前项目框中
                            Show_Working_Directory();
                        }
                        //若失败，将异常信息显示在消息栏中
                        else
                        {
                            ui->Command_Block->insertPlainText(QStringLiteral("项目创建失败,子目录I未成功创建\n"));
                        }
                    }
                    //若失败，将异常信息显示在消息栏中
                    else
                    {
                        ui->Command_Block->insertPlainText(QStringLiteral("项目创建失败,子目录prO未成功创建\n"));
                    }
                }
                //若失败，将异常信息显示在消息栏中
                else
                {
                    ui->Command_Block->insertPlainText(QStringLiteral("项目创建失败,子目录prE未成功创建\n"));
                }
            }
            //若失败，将异常信息显示在消息栏中
            else
            {
                ui->Command_Block->insertPlainText(QStringLiteral("项目创建失败,状态文件未创建成功\n"));
            }
        }
        //若失败，将异常信息显示在消息栏中
        else
        {
            ui->Command_Block->insertPlainText(QStringLiteral("项目已经存在，请修改项目名\n"));
        }
    }
}

//清扫函数定义，用于在打开新项目时清理旧项目所占用的资源
void MainWindow::Sweeper()
{
    //依次清理图像列表，原始图像显示框，处理图像显示框，当前项目框与项目路径
    ui->File_Viewer->clear();
    ui->Prime_Photo->clear();
    ui->Processed_Photo->clear();
    ui->Dir_Viewer->clear();
    Project_Path = "";

}

//子目录prE/prO创建函数定义，用于根据Current_Project_Path中路径创建其下子目录prE与prO
bool MainWindow::Create_a_Folder(QString Current_Project_Path)
{
    QDir Current_Dir;
    //以Current_Project_Path中存放的路径创建相应文件夹
    //若成功，则返回true
    if(Current_Dir.mkdir(Current_Project_Path))
    {
        ui->Command_Block->insertPlainText(QStringLiteral("子目录")
                                           +Current_Project_Path
                                           +QStringLiteral("创建成功\n"));
        return true;
    }
    //若失败，，将异常信息显示在消息栏中，并返回false
    else
    {
        ui->Command_Block->insertPlainText(QStringLiteral("子目录")
                                           +Current_Project_Path
                                           +QStringLiteral("创建失败\n"));
        return false;
    }
}

//状态文件Image_Status.txt创建函数定义，用于根据Current_Project_Path中路径创建其下状态文件Image_Status.txt
bool MainWindow::Create_a_Statue_Txt(QString New_Project_Path)
{
    //以New_Project_Path+/Image_Status.txt为路径创建QFile类对象
    QFile IS_File(New_Project_Path+QDir::separator()+QLatin1String("Image_Status.txt"));
    //通过open的方式创建.txt文件（若在所给路径下无需要打开的相应文件，则自动创建）
    if(!IS_File.open(QIODevice::WriteOnly|QIODevice::Text))
    {
        ui->Command_Block->insertPlainText(QStringLiteral("无法创建状态文件\n"));
        return false;
    }
    IS_File.close();
    //检测.txt文件是否被成功创建
    //若成功，则返回true
    if(IS_File.exists())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("状态文件创建成功\n"));
        return true;
    }
    //若失败，将异常信息显示在消息栏中，并返回false
    else
    {
        ui->Command_Block->insertPlainText(QStringLiteral("状态文件创建失败\n"));
        return false;
    }
}

//项目名称显示函数定义，用于将项目名显示在主界面的当前项目框中
void MainWindow::Show_Working_Directory()
{
    //先判断当前项目中是否有正在被显示的路径
    //若有，则先清除显示,若无，则跳过
    if(!(ui->Dir_Viewer->text()).isEmpty())
    {
        ui->Dir_Viewer->clear();
    }
    //将新的项目名显示在主界面的当前项目框中
    QString Temp_Project_Path = Project_Path;
    QDir Temp_Project_Dir(Temp_Project_Path.remove("\\proJ"));
    ui->Dir_Viewer->setText(Temp_Project_Dir.dirName());
}

//图像导入按钮点击函数定义，用于将用户选定图像导入工程
void MainWindow::Import_Button_Clicked()
{
    //创建QStringList类的Origin_Photos对象，并以列表的形式顺序储存所有用户选择图像的文件名
    QStringList Origin_Photos =  QFileDialog::getOpenFileNames(
                this,
                "Select one or more files to open",
                "/home",
                "Images (*.png *.xpm *.jpg)");
    //将Origin_Photos对象传入Import_to_List函数，准备将文件导入项目
    Import_to_List(Origin_Photos);
}

//图像导入函数定义，用于将用户选定图像导入工程
void MainWindow::Import_to_List(QStringList PhotoList)
{
    //先判断所传入PhotoList是否为空，若是，将异常信息显示在消息栏中，若否，则继续
    if(PhotoList.isEmpty())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("文件获取失败\n"));
    }
    //再判断Project_Path是否为空，若否，则准备导入图像
    else if(!Project_Path.isEmpty())
    {
        //将prE文件夹路径作为导入图像的目标路径Object_Path
        QString Object_Path = Project_Path+QDir::separator()+QLatin1String("prE");
        //判断目标路径下prE文件夹是否存在
        //若存在，则开始导入
        if (!Object_Path.isEmpty())
        {
            //设置图像导入状态标志为true
            bool Import_State = true;
            //通过循环，根据PhotoList列表中图像路径，将所有图像依次复制到prE文件夹中，
            //在每次复制后，将当前复制到prE文件夹中的图像的名称显示到图像列表中
            for (int i = 0; i < PhotoList.size(); ++i)
            {
                QFile Origin_Photo(PhotoList.at(i));
                //复制第i个图像入prE文件夹，并判断图像复制是否成功
                //若成功，则准备将该图像名称显示到图像列表中，并将该图像状态写入.txt文件
                if(Origin_Photo.copy(Object_Path + QDir::separator() + QFileInfo(Origin_Photo).fileName()))
                {
                    QFile Pre_File(Object_Path + QDir::separator() + QFileInfo(Origin_Photo).fileName());
                    QString Pre_Photo = QFileInfo(Pre_File).fileName();
                    //将该图像名称显示到图像列表中
                    ui->File_Viewer->addItem(Pre_Photo);
                    //调用图像状态编辑函数，将该图像状态标志写入.txt文件（图像名称，图像标号（从文件尾append0/修改第几张图片n）,图像状态（未检测0/不存在溢油1/存在溢油2））
                    Statue_Editor(Pre_Photo,0,0);
                }
                //若失败，将图像导入状态标志设置为false，并将异常信息显示在消息栏中
                else
                {
                    Import_State = false;
                    ui->Command_Block->insertPlainText(QLatin1String("图像")+PhotoList.at(i)+QLatin1String("导入失败\n"));
                }
            }
            //当循环结束后，判断图像导入状态标志是否仍为true
            //若是，则说明每次图像导入操作均成功，则图像导入成功，准备显示图像状态icon
            if(Import_State)
            {
                ui->Command_Block->insertPlainText(QStringLiteral("图像导入成功\n"));
                Show_Item_Icon();
            }
        }
        //若不存在，将异常信息显示在消息栏中
        else
        {
            ui->Command_Block->insertPlainText(QStringLiteral("未找到项目子目录prE\n"));
        }
    }
    //若是，将异常信息显示在消息栏中
    else
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到项目路径\n"));
    }
}

//图像删除函数定义，用于完全删除所选图像（图像列表，prE文件夹，prO文件夹，状态文件，原始图像框，检测图像框）
void MainWindow::Delete_an_Image(QListWidgetItem *item)
{
    QString Item_Name = item->text();
    //prE文件夹，prO文件夹；状态文件
    if(Image_Sweeper(Item_Name)&&Statue_Sweeper(Item_Name))
    {
        //ui界面上删除item的存在（图像列表，原始图像框，检测图像框）
        ui->Prime_Photo->clear();
        ui->Processed_Photo->clear();
        int Item_row = ui->File_Viewer->row(const_cast<QListWidgetItem *>(item));
        QListWidgetItem *Dying_Item = ui->File_Viewer->takeItem(Item_row);
        if(Dying_Item)
        {
            delete Dying_Item;
        }
    }
    else
        ui->Command_Block->insertPlainText(QStringLiteral("删除失败\n"));
}

//文件夹清理函数定义，用于在prE、prO文件夹内以给定Item_Name删除Image-------------------------------------逻辑可以优化
bool MainWindow::Image_Sweeper(QString Item_Name)
{
    QString prE_Path = Project_Path+QDir::separator()+QLatin1String("prE")+QDir::separator()+Item_Name;
    QFile prE_Image(prE_Path);
    if(prE_Image.remove())
    {
        QString prO_Path = prE_Path.replace(QLatin1String("prE"),QLatin1String("prO"));
        QFile prO_Image(prO_Path);
        prO_Image.remove();
        QString I_Path = prO_Path.replace(QLatin1String("prO"),QLatin1String("I")+QDir::separator()+QLatin1String("I0")).replace(".png",QLatin1String("_I0.png"));
        QFile I0_Image(I_Path);
        if(I0_Image.exists())
        {
            if(I0_Image.remove())
            {
                QFile I45_Image(I_Path.replace(QLatin1String("I0"),QLatin1String("I45")));
                if(I45_Image.remove())
                {
                    QFile I90_Image(I_Path.replace(QLatin1String("I45"),QLatin1String("I90")));
                    if(I90_Image.remove())
                    {
                           QFile I135_Image(I_Path.replace(QLatin1String("I90"),QLatin1String("I135")));
                           return I135_Image.remove();
                    }
                }
            }
        }
        else
            return true;
    }
    return false;
}

//状态文件清理函数，用于在状态文件夹中以给定Item_Name删除Image相关信息
bool MainWindow::Statue_Sweeper(QString Item_Name)
{
    return Statue_Editor(Item_Name,-1,0);
}

//图像状态编辑函数定义，用于根据给定的图像名，图像标号与图像状态编辑图像状态文件
bool MainWindow::Statue_Editor(QString File_Name,int Line, int Process_State)
{
    //建立QFile类的状态文件Statue_File，用于存储状态文件路径
    QFile Statue_File(Project_Path+QDir::separator()+QLatin1String("Image_Status.txt"));
    //先检查项目中是否含有状态文件
    //若无，判定项目破损，将异常信息显示在消息栏中
    if(!Statue_File.exists())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到状态文件\n"));
        return false;
    }
    //若有，准备更改文件中图像状态标志
    else
    {
        //先根据图像标号line选择将要进行的行为
        //若line为0，则直接在原状态文件结尾添加图像名与状态
        if(!Line)
        {
            Statue_File.open(QIODevice::Append);
            QTextStream out(&Statue_File);
            out <<File_Name<<endl<<Process_State<<endl;
            Statue_File.close();
        }
        //若line=n非0，说明需要修改第n个图像的状态
        else
        {
            //先创建中间临时文件，将原文件逐行拷贝入中间临时文件，只将原文件第2n行的原状态替换为传入的参数Process_State
            QTemporaryFile temp_file;
            temp_file.open();
            Statue_File.open(QIODevice::ReadWrite);
            QTextStream out(&temp_file);
            if(Line == -1)
            {
                File_Name.append("\n");
                for(int processing_line=0;!Statue_File.atEnd();processing_line++)
                {
                    QString processing_line_string = Statue_File.readLine();
                    if(processing_line_string == File_Name)
                    {
                        Statue_File.readLine();
                        processing_line++;
                    }
                    else
                    {
                        out<<processing_line_string;
                    }
                }
            }
            else
            {
                for(int processing_line=0;!Statue_File.atEnd();processing_line++)
                {

                    QString processing_line_string = Statue_File.readLine();
                    if(processing_line==Line)
                    {
                        out<<Process_State<<endl;
                    }
                    else
                    {
                        out<<processing_line_string;
                    }

                }
            }
            temp_file.close();
            Statue_File.close();
            //中间临时文件完全拷贝修改完成后，将原文件删除
            //若无法删除，将异常信息显示在消息栏中
            if(!Statue_File.remove(Project_Path+QDir::separator()+QLatin1String("Image_Status.txt")))
            {
                ui->Command_Block->insertPlainText(QStringLiteral("无法移除原状态文件\n"));
                return false;
            }
            //若可以删除，将临时文件拷贝为新状态文件并存入项目
            else
            {
                //若无法拷贝，判定为状态文件丢失，将异常信息显示在消息栏中
                //由于中间临时文件在QTemporaryFile类的temp_file对象被销毁后自动销毁，故无需主动删除
                if(!temp_file.copy(Project_Path+QDir::separator()+QLatin1String("Image_Status.txt")))
                {
                    ui->Command_Block->insertPlainText(QStringLiteral("修改后的状态文件丢失\n"));
                    return false;
                }
            }
        }
    }
    return true;
}

//打开文件函数定义，用于打开项目
void MainWindow::Open_a_Project()
{
    //先判断当前是否有项目正处于打开状态（通过Project_Path是否存有非空项目路径的方式）
    //若有项目正处于打开状态，先进行当前项目的收尾工作，若无，则跳过
    if(!Project_Path.isEmpty())
    {
       emit Call_Sweeper();
    }
    //获取用户输入的项目路径，并存入Project_Path
    Project_Path = QFileDialog::getExistingDirectory(this, tr("Open Directory"),
                                                     "/home",
                                                     QFileDialog::ShowDirsOnly
                                                     | QFileDialog::DontResolveSymlinks);
    //根据输入的项目路径，写出proJ文件夹的路径
    Project_Path.append(QDir::separator()+QLatin1String("proJ"));
    //若在项目路径下找不到文件夹proJ，将异常信息显示在消息栏中
    if(Project_Path.isEmpty())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到待创建项目路径\n"));
    }
    //若找到，则先写出prE、prO文件夹与状态文件的路径，再分别检查该文件夹中是否含有prE、prO文件夹与状态文件
    else
    {
        QString temp_prE = Project_Path.append(QDir::separator()+QLatin1String("prE"));
        QString temp_prO = Project_Path.replace("prE","prO");
        QString temp_Image_Status = Project_Path.replace("prO","Image_Status.txt");
        Project_Path.remove(QDir::separator()+QLatin1String("Image_Status.txt"));
        QDir Check_prE(temp_prE);
        QDir Check_prO(temp_prO);
        QFile Check_Image_Status(temp_Image_Status);
        //若任意一个不存在，判定为工程文件缺失，将异常信息显示在消息栏中
        if(!Check_prE.exists()||!Check_prO.exists()||!Check_Image_Status.exists())
        {
            ui->Command_Block->insertPlainText(QStringLiteral("项目不完整，无法打开该项目\n"));
        }
        //若存在，则将prE中图像的名称依次导入图像列表，将Project_Path显示于当前项目框中，并显示每个图像的状态icon
        else
        {
            //将prE中图像的名称依次导入图像列表
            QStringList PhotoList(Check_prE.entryList(QDir::Files | QDir::NoDotAndDotDot));
            for (int i = 0; i < PhotoList.size(); ++i)
            {
                    QListWidgetItem *Item = new QListWidgetItem(QIcon(""),PhotoList.at(i));
                    ui->File_Viewer->addItem(Item);
            }
            ui->Command_Block->insertPlainText(QStringLiteral("项目打开成功\n"));
            //将Project_Path显示于当前项目框中
            Show_Working_Directory();
            //显示每个图像的状态icon
            Show_Item_Icon();
        }
    }
}

//图像状态icon显示函数定义，用于显示与更改图像状态icon
void MainWindow::Show_Item_Icon()
{
    //现根据Project_Path写出状态文件的路径
    QFile statue_file(Project_Path+QDir::separator()+QLatin1String("Image_Status.txt"));
    //先判断状态文件是否存在
    //若否，将异常信息显示在消息栏中
    if(!statue_file.exists())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到状态文件\n"));
    }
    //若是，则依次读取状态文件中的行，将状态文件中的图像名称与图像列表中的图像名称进行匹配，
    //并根据状态文件中该图像的状态标志将不同的icon添加到图像列表中的图像名前
    else
    {
        statue_file.open(QIODevice::ReadOnly);
        for(int processing_line=0;!statue_file.atEnd();processing_line++)
        {
            //依次读取状态文件中的行，将状态文件中的图像名称与图像列表中的图像名称进行匹配
            QString processing_line_string = QString::fromUtf8(statue_file.readLine().trimmed());
            QList<QListWidgetItem *> edit_item = ui->File_Viewer->findItems(processing_line_string,0);
            //若匹配成功，则准备读取状态文件中该图像的状态标志
            if(!edit_item.isEmpty())
            {
                QString processing_line_statue = QString::fromUtf8(statue_file.readLine().trimmed());
                processing_line++;
                //若状态标志为1，则图像检测结果为检测到溢油
                if(processing_line_statue=="1")
                {
                    edit_item.at(0)->setIcon(QIcon(":/Images/yellow.png"));
                }
                //若状态标志为-1，则图像检测结果为未检测到溢油
                else if(processing_line_statue=="-1")
                {
                    edit_item.at(0)->setIcon(QIcon(":/Images/green.png"));
                }
                //若状态标志为-1，则图像未检测
                else
                {
                    edit_item.at(0)->setIcon(QIcon(":/Images/brown.png"));
                }
            }
        }
    }
}

//图片显示函数定义，用于根据图像列表中选择的图像名称将原始图像与检测图像（若存在）显示在原始图像框和处理图像框中
void MainWindow::Show_Image()
{
    //创建QListWidgetItem类的对象指针Current_Picture并指向用户在图像列表中选择的item
    QListWidgetItem* Current_Image = ui->File_Viewer->QListWidget::currentItem();
    //读取所指向item的text（该图像名）
    //若text为空，则判定选取操作失败，将异常信息显示在消息栏中
    if(Current_Image->text().isEmpty())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("图片选取失败\n"));
    }
    //若非空，则准备显示原始图像与检测图像（若存在）
    else
    {
        //将Current_Picture指针传入原始图像显示函数，准备显示原始图像
        Show_Prime_Image(Current_Image);
        //将Current_Picture指针传入检测图像显示函数，准备显示检测图像
        Show_Processed_Image(Current_Image);
    }
}

//原始图像显示函数定义，用于在原始图像框中显示原始图像
void MainWindow::Show_Prime_Image(QListWidgetItem* Selected_Image)
{
    //根据所传入指针写出原始图像绝对路径，并存入Prime_Image
    QString Prime_Image = Project_Path+QDir::separator()+QLatin1String("prE")+QDir::separator()+Selected_Image->text();
    //以Prime_Image构造QImage类的Image对象
    QImage Image(Prime_Image);
    //将Image传入图像缩放函数，获取缩放因子
    double Scale_Factor = Image_Scaler(Image);
    //利用缩放因子缩放图像并显示
    int New_Width = Scale_Factor*Image.width();
    int New_Height = Scale_Factor*Image.height();
    QString html = QString("<img src='%1' width='%2' height='%3'/>").arg(Prime_Image).arg(New_Width).arg(New_Height);
    ui->Prime_Photo->setHtml(html);
}

//检测图像显示函数定义，用于在检测图像框中显示经检测后图像
void MainWindow::Show_Processed_Image(QListWidgetItem * Selected_Image)
{
    //根据所传入指针写出检测图像绝对路径，并存入Processed_Image
    QString Processed_Image = Project_Path+QDir::separator()+QLatin1String("prO")+QDir::separator()+Selected_Image->text();
    QFile Processed_File(Processed_Image);
    if(!Processed_File.exists())
    {
    //图像还未被检测，直接跳过
    }
    else
    {
        //以Processed_Image构造QImage类的Image对象
        QImage Image(Processed_Image);
        //将Image传入图像缩放函数，获取缩放因子
        double Scale_Factor = Image_Scaler(Image);
        //利用缩放因子缩放图像并显示
        int New_Width = Scale_Factor*Image.width();
        int New_Height = Scale_Factor*Image.height();
        QString html = QString("<img src='%1' width='%2' height='%3'/>").arg(Processed_Image).arg(New_Width).arg(New_Height);
        ui->Processed_Photo->setHtml(html);

    }
}

//图像缩放函数定义，用于计算能够将任意大小的图像缩放至恰好能够不超过图像框任意边界的伸缩因子
double MainWindow::Image_Scaler(QImage Image)
{
    int Widget_Lenth(0),New_Lenth(0),Image_Lenth(0);
    if (Image.width()>=Image.height())
    {
        Widget_Lenth = ui->Prime_Photo->width()-10;
        Image_Lenth = Image.width();
    }
    else
    {
        Widget_Lenth = ui->Prime_Photo->height()-10;
        Image_Lenth = Image.height();
    }
    New_Lenth =qMin(Image_Lenth,Widget_Lenth);
    double Scale_Factor =  double(New_Lenth)/Image_Lenth;
    return Scale_Factor;
}

//溢油检测函数定义，用于依次检测图像列表中的图像是否存在溢油，相应的生成检测图像并更改状态文件
void MainWindow::Exam_Button_Clicked()
{
    int i(0);
    //遍历图像列表中的所有图像，依次检测并生成检测图像，改变状态文件中的相应行
    for(i=0;i<ui->File_Viewer->count();i++)
    {
        //创建QListWidgetItem类的对象指针Tmp_Item并指向用户在图像列表中选择的item
        QListWidgetItem * Tmp_Item = ui->File_Viewer->item(i);
        //根据Tmp_Item指针写出当前待检测图像的绝对路径，并存入imgPath
        QString imgPath = Project_Path+QDir::separator()+QLatin1String("prE")+QDir::separator()+Tmp_Item->text();
        //以imgPath构造QImage类的img对象
        QImage  img(imgPath);
        if (img.isNull()) {
            QMessageBox::warning(this, "error", "fail load pic!");
        }
        QString model = QCoreApplication::applicationDirPath() + "/models.onnx";
        ONNXInfer infer(model, /*useCUDA=*/true);
        if (!infer.isLoaded()) {
            QMessageBox::warning(this, "error", "fail load onnx!");
        }
        int process_state=0;
        qDebug()<<"[the Time before RUN is:]"<<QTime::currentTime().toString("hh:mm:ss.zzz")<<endl;
        //run onnx模型，生成检测图像并以此构造QImage类的pred对象
        QImage pred = infer.run(img,process_state);
        qDebug()<<"[the Time after RUN is:]"<<QTime::currentTime().toString("hh:mm:ss.zzz")<<endl;
        pred = pred.scaled(img.width(),img.height(),Qt::IgnoreAspectRatio);
        if (pred.isNull()) {
            QMessageBox::warning(this, "error", "fail infer!");
        }
        //写出prO文件夹路径并存入ProPath
        QString ProPath = imgPath.replace("prE","prO");
        //以ProPath中路径保存pred图像
        //若失败，则将异常输出于QMessageBox
        if(!pred.save(ProPath))
        {
            QMessageBox::warning(this, "error", "save error");
        }
        //调用状态文件查找函数，找到状态文件中相应图像状态，并根据检测结果更改状态
        int edit_line = Statue_Finder(Tmp_Item->text());
        Statue_Editor(Tmp_Item->text(),edit_line,process_state);
    }
    //调用图像状态icon显示函数，根据状态文件显示图像状态icon
    Show_Item_Icon();
}

//状态文件查找函数定义，根据所传入file_name找到状态文件中相应文件，返回其状态标志所对应的行数
int MainWindow::Statue_Finder(QString file_name)
{
    //写出状态文件路径，通过状态文件构造QFile类的statue_file对象
    QFile statue_file(Project_Path+QDir::separator()+QLatin1String("Image_Status.txt"));
    //若statue_file对象不存在，则判定状态文件不存在，将异常信息显示在消息栏中
    if(!statue_file.exists())
    {
        ui->Command_Block->insertPlainText(QStringLiteral("未找到状态文件\n"));
    }
    //若存在，则逐行匹配状态文件的内容与file_name并同时记录行数，直到找到对应文件名，则返回其状态标志所对应的行数（文件名所对应行数的下一行）
    else
    {
        statue_file.open(QIODevice::ReadOnly);
        //遍历状态文件的每一行，逐行匹配
        for(int processing_line=0;!statue_file.atEnd();processing_line++)
        {
            //若匹配到，则停止匹配，并返回当前行数+1（即状态标志所对应的行数）
            if(statue_file.readLine().trimmed()==file_name.toUtf8())
            {
                statue_file.close();
                return processing_line+1;
            }
        }
        statue_file.close();
    }
    return 0;
}

//退出函数，用于退出应用前的收尾工作
void MainWindow::Quit_Button_Clicked()
{
    emit Call_Sweeper();
    close();
}

//刷新函数定义，用于刷新按钮状态
void MainWindow::Refresher()
{
    //根据用户对按钮的操作更新按钮状态，保证无非法操作的发生
    //在用户未连接相机时，不允许用户执行开始采样，图像采集或停止采样操作，只允许用户执行连接相机或断开连接操作
    if(!is_Connect_Button_Clicked)
    {
        ui->Connect->setEnabled(true);
        ui->Sampling->setEnabled(false);
        ui->Pick_Frame->setEnabled(false);
        ui->Stop_Sampling->setEnabled(false);
        ui->Disconnect->setEnabled(false);
    }
    //当已连接相机后，不允许用户再执行连接相机操作，并进一步判断是否已执行开始采样操作（开始采样按钮是否被按下）
    else
    {
        ui->Connect->setEnabled(false);
        //若未执行，则不允许用户执行图像采集或停止采样操作，只允许用户执行开始采样或断开连接操作
        if(!is_Sampling_Button_Clicked)
        {
            ui->Sampling->setEnabled(true);
            ui->Disconnect->setEnabled(true);
            ui->Pick_Frame->setEnabled(false);
            ui->Stop_Sampling->setEnabled(false);
        }
        //若已执行，则不允许用户再执行开始采样，只允许用户执行图像采集，停止采样操作，
        //同时，由于在开始采样后直接使相机断开连接是不安全的，故不允许用户执行断开连接操作
        else
        {
            ui->Pick_Frame->setEnabled(true);
            ui->Stop_Sampling->setEnabled(true);
            ui->Sampling->setEnabled(false);
            ui->Disconnect->setEnabled(false);        
        }
    }
}

//连接相机函数定义，当连接相机按钮被点击后，调用此函数，将相机硬件与软件接口建立连接
void MainWindow::Connect_Camera_Button_Clicked()
{
    try
    {
        //初始化相机
        IGXFactory::GetInstance().Init();
        //遍历所有可用相机
        GxIAPICPP::gxdeviceinfo_vector vecDeviceInfo;
        IGXFactory::GetInstance().UpdateDeviceList(1000, vecDeviceInfo);
        for (uint32_t i = 0; i < vecDeviceInfo.size(); ++i)
        {
            qDebug() << vecDeviceInfo[i].GetVendorName() <<endl;
            qDebug() << vecDeviceInfo[i].GetModelName() <<endl;
        }
        if(vecDeviceInfo.size()>0)
        {
            GxIAPICPP::gxstring strMAC = vecDeviceInfo[0].GetMAC();
            GxIAPICPP::gxstring strIPAddress = vecDeviceInfo[0].GetIP();
            GxIAPICPP::gxstring strSubnetMask = vecDeviceInfo[0].GetSubnetMask();
            GxIAPICPP::gxstring strDefaultGateway = vecDeviceInfo[0].GetGateway();
            GxIAPICPP::gxstring strUserID = vecDeviceInfo[0].GetUserID();

            qDebug() << strMAC <<endl;
            qDebug() << strIPAddress <<endl;
            qDebug() << strSubnetMask <<endl;
            qDebug() << strDefaultGateway <<endl;
            qDebug() << strUserID <<endl;
            //打开所有可用相机中的第一个
            GxIAPICPP::gxstring SN = vecDeviceInfo[0].GetSN();
            objDevicePtr = IGXFactory::GetInstance().OpenDeviceBySN(SN, GX_ACCESS_CONTROL);
            //获取远端属性控制器
            objFeatureControlPtr = objDevicePtr->GetRemoteFeatureControl();
            //更改按键状态
            is_Connect_Button_Clicked = true;
            Refresher();
        }
        else
            qDebug()<<"[Camera]:can't find the camera"<<endl;
    }
    catch (CGalaxyException &e)
    {
        qDebug()<<"[Camera_Error_On]error code:"<<e.GetErrorCode()<<endl;
        qDebug()<<"[Camera_Error_On]error information:"<<e.what()<<endl;
    }
}

//采样函数定义，当开始采样按钮被点击后，调用此函数，配合回调函数建立视频流，配合刷新函数实现图像的显示
void MainWindow::Sampling_Button_Clicked()
{
    try
    {
        uint32_t StreamNum = objDevicePtr->GetStreamCount();
        if (StreamNum > 0)
        {
            //设备打开流通道
            objStreamPtr = objDevicePtr->OpenStream(0);
            GX_DEVICE_CLASS_LIST objDeviceClass = objDevicePtr->GetDeviceInfo().GetDeviceClass();
            if (GX_DEVICE_CLASS_GEV == objDeviceClass)
            {
                //判断设备是否支持流通道数据包功能
                if (true == objFeatureControlPtr->IsImplemented("GevSCPSPacketSize"))
                {
                //获取当前网络环境的最优包长值
                int nPacketSize = objStreamPtr->GetOptimalPacketSize();
                //将最优包长值设置为当前设备的流通道包长值
                objFeatureControlPtr->GetIntFeature(
                "GevSCPSPacketSize")->SetValue(nPacketSize);
                }
                ICaptureEventHandler* pCaptureEventHandler = this;
                objStreamPtr->RegisterCaptureCallback(pCaptureEventHandler,nullptr);
                //设置采集 buffer 个数
                objStreamPtr->SetAcqusitionBufferNumber(10);
                //使流通道开始采集
                objStreamPtr->StartGrab();
                //获取远端属性控制器
                //objFeatureControlPtr = objDevicePtr->GetRemoteFeatureControl();
                //设置心跳300s
                objFeatureControlPtr->GetIntFeature("GevHeartbeatTimeout")->SetValue(300000);
                //向设备发送采集命令
                objFeatureControlPtr->GetCommandFeature("AcquisitionStart")->Execute();
                //更改按键状态
                is_Sampling_Button_Clicked = true;
                Refresher();
            }
        }
    }
    catch (CGalaxyException &e)
    {
        qDebug()<<"[Camera_Error_Start]error code:"<<e.GetErrorCode()<<endl;
        qDebug()<<"[Camera_Error_Start]error information:"<<e.what()<<endl;
    }
}

//采集函数定义，当图像采集按钮被点击后，调用此函数，实现以pic_yyyyMMddhhmmsszzz的格式命名当前帧图像并存入项目文件prE文件夹，
//将图像名称显示在图像列表中，并相应更改状态文件
void MainWindow::Pick_Button_Clicked()
{
    QDateTime Current_Time = QDateTime::currentDateTime();
    QString Image_Name = Current_Time.toString("pic_yyyyMMddhhmmsszzz").append(".png");
    QString Dir_Name = Project_Path + QDir::separator() + QLatin1String("prE") + QDir::separator();
    QString Absolute_Path = Dir_Name + Image_Name;
    QImage New_Image = (ui->Stream_1->pixmap())->toImage();
    New_Image.save(Absolute_Path,"PNG");
    ui->File_Viewer->addItem(Image_Name);
    Statue_Editor(Image_Name,0,0);
    Show_Item_Icon();
    Dir_Name.replace(QLatin1String("prE"),QLatin1String("I")).append(QLatin1String("I0")+ QDir::separator());
    Image_Name.replace(".png",QLatin1String("_I0.png"));
    Absolute_Path = Dir_Name + Image_Name;
    //
    New_Image = calculator->Get_I0();
    New_Image.save(Absolute_Path,"PNG");
    //
    Absolute_Path.replace(QLatin1String("I0"),QLatin1String("I45"));
    New_Image = calculator->Get_I45();
    New_Image.save(Absolute_Path,"PNG");
    //
    Absolute_Path.replace(QLatin1String("I45"),QLatin1String("I90"));
    New_Image = calculator->Get_I90();
    New_Image.save(Absolute_Path,"PNG");
    //
    Absolute_Path.replace(QLatin1String("I90"),QLatin1String("I135"));
    New_Image = calculator->Get_I135();
    New_Image.save(Absolute_Path,"PNG");
}

//结束采样函数定义，当结束采样按钮被点击后，调用此函数，销毁视频流并释放相应资源
void MainWindow::End_Button_Clicked()
{
    try
    {
        //向设备发送停止命令
        objFeatureControlPtr->GetCommandFeature("AcquisitionStop")->Execute();
        //使通道停止采集
        objStreamPtr->StopGrab();
        //注销采集回调函数
        objStreamPtr->UnregisterCaptureCallback();
        //当用户不使用流对象的时候，需要将其销毁
        objStreamPtr->Close();
        //更改按键状态
        is_Sampling_Button_Clicked = false;
        Refresher();
    }
    catch (CGalaxyException &e)
    {
        qDebug()<<"[Camera_Error_End]error code:"<<e.GetErrorCode()<<endl;
        qDebug()<<"[Camera_Error_End]error information:"<<e.what()<<endl;
    }
}

//断开连接函数定义，当断开连接按钮被点击后，调用此函数，断开与相机的连接并释放相应资源
void MainWindow::Quit_Camera_Button_Clicked()
{
    try
    {
        //断连相机
        if(!objDevicePtr.IsNull())
        {
            objDevicePtr->Close();
            //反初始化相机
            IGXFactory::GetInstance().Uninit();
        }
        is_Connect_Button_Clicked = false;
        Refresher();
    }
    catch (CGalaxyException &e)
    {
        qDebug()<<"[Camera_Error_Off]error code:"<<e.GetErrorCode()<<endl;
        qDebug()<<"[Camera_Error_Off]error information:"<<e.what()<<endl;
    }
}

//重写的继承于ICaptureEventHandler虚基类的回调函数定义，在相机接收到每一帧图像后被调用，
//将接收到的图像存入Image_Picked并发送Call_Calculator信号通知UI线程
void MainWindow::DoOnImageCaptured(CImageDataPointer &frame, void *pUserParam)
{
    try
    {
        //强行使用pUserParam,减少warning
        pUserParam = nullptr;
        if(frame->GetStatus() == GX_FRAME_STATUS_SUCCESS)
        {
            qint64 m_width = frame->GetWidth();
            qint64 m_height = frame->GetHeight();
            uchar* pbit = (uchar*)frame->GetBuffer();
            QImage newImage(pbit, m_width, m_height, QImage::Format_Grayscale8);
            double d = objFeatureControlPtr->GetFloatFeature("CurrentAcquisitionFrameRate")->GetValue();
            qDebug() << "FPS:" << d;
            Image_Picked = newImage;
            //当采样操作开始执行后，产生视频流并将以一定帧数采集到的图像传输到UI线程
            if (!Image_Picked.isNull() && is_Sampling_Button_Clicked)
                {
                    QMetaObject::invokeMethod(this, [this]()
                    {
                        if(!Image_Picked.isNull() && is_Sampling_Button_Clicked && !calculator->Busy_Statue_Check())
                        {
                            emit Call_Calculator(Image_Picked.copy());
                        }
                     });
                }
        }
        else
        {
            qDebug()<<"Recieve an incomplete Image";
        }
    }
    catch (CGalaxyException &e)
    {
        qDebug()<<"[Camera_Error_Store]error code:"<<e.GetErrorCode()<<endl;
        qDebug()<<"[Camera_Error_Store]error information:"<<e.what()<<endl;
    }
}

void MainWindow::Show_Calculated_Image()
{
    QPixmap pOrigine= QPixmap::fromImage(calculator->Get_Origin());
    QPixmap pS0 = QPixmap::fromImage(calculator->Get_S0());
    QPixmap pAOP = QPixmap::fromImage(calculator->Get_AOP());
    QPixmap pDOP = QPixmap::fromImage(calculator->Get_DOLP());
    ui->Stream_1->setPixmap(pOrigine);
    ui->Mstream_1->setPixmap(pOrigine);
    ui->Stream_2->setPixmap(pS0);
    ui->Mstream_2->setPixmap(pS0);
    ui->Stream_3->setPixmap(pAOP);
    ui->Mstream_3->setPixmap(pAOP);
    ui->Stream_4->setPixmap(pDOP);
    ui->Mstream_4->setPixmap(pDOP);
}




