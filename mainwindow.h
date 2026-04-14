#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "onnx_infer.h"
#include "Calculate_4Images.h"

#include <QMainWindow>
#include <QQueue>
#include <QThread>
#include<GalaxyIncludes.h>

//前向引用声明
QT_BEGIN_NAMESPACE
namespace Ui { class Camera_V2; }
class Camera;
class QListWidgetItem;
QT_END_NAMESPACE



//主窗口类MainWindow声明
class MainWindow : public QMainWindow,
                   public ICaptureEventHandler//公有继承ICaptureEventHandler虚基类，
                                              //用于获得DoOnImageCaptured虚函数，重写后实现回调采集功能
{
    Q_OBJECT

public:
    //构造函数
    MainWindow(QWidget *parent = nullptr);
    //析构函数
    ~MainWindow();

protected:
    //声明事件过滤器，用于监听并处理delete与backspace按键按下事件
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    //.ui文件指针，用于访问主界面控件
    Ui::Camera_V2 *ui;
    //文件路径，用于生成、访问、修改项目文件
    QString Project_Path;
    //Camera类对象指针，用于访问子窗口Camera
    Camera* camera;
    //相机部分智能指针
    CGXDevicePointer objDevicePtr;
    CGXStreamPointer objStreamPtr;
    CGXFeatureControlPointer objFeatureControlPtr;
    ICaptureEventHandler* pCaptureEventHandler = NULL;
    //相机部分按键状态判断标志
    bool is_Connect_Button_Clicked = false;
    bool is_Sampling_Button_Clicked = false;
    //相机图像存储
    QImage Image_Picked;
    //当前采集图像
    QPixmap Current_Pixmap;
    //私有成员函数
    void Show_Working_Directory();
    void Show_Prime_Image(QListWidgetItem * Selected_Picture);
    void Show_Processed_Image(QListWidgetItem *Selected_Picture);
    bool Create_a_Folder(QString Current_Path);
    bool Create_a_Statue_Txt(QString Current_Path);
    double Image_Scaler(QImage Image);
    bool Statue_Editor(QString file_name,int line=-1,int process_state=0);
    int Statue_Finder(QString file_name);
    void Show_Item_Icon();
    void Import_to_List(QStringList PhotoList);
    void Delete_an_Image(QListWidgetItem *item);
    bool Image_Sweeper(QString Item_Name);
    bool Statue_Sweeper(QString Item_Name);
    //继承于ICaptureEventHandler虚基类的虚函数DoOnImageCaptured，用于回调采集（每当相机采集到一帧图像后，自动调用此函数，实现图像的处理与现实）
    void DoOnImageCaptured(CImageDataPointer& frame, void* userpara) override;
    //图像处理函数，用于得到S0,AOP，DOLP并显示
    void Image_processer(QImage Original_Image);
    //处理图像显示函数
    void Show_Calculated_Image();
    //新线程，用于执行Calculate_4Images算法
    QThread Calculate_Thread;
    //算法类，用于执行Calculate_4Images算法
    Calculate_4Images* calculator;

//MainWindow类中的信号
signals:
    void Current_Item_Been_Changed();
    void Call_Sweeper();
    void Call_Calculator(QImage New_Image);

//MainWindow类中的槽函数
private slots:
    void Create_a_Project();
    void Open_a_Project();
    void Import_Button_Clicked();
    void Exam_Button_Clicked();
    void Show_Image();
    void Quit_Button_Clicked();
    void Sweeper();
    //相机部分信号
    void Refresher();
    void Connect_Camera_Button_Clicked();
    void Sampling_Button_Clicked();
    void Pick_Button_Clicked();
    void End_Button_Clicked();
    void Quit_Camera_Button_Clicked();
};



#endif // MAINWINDOW_H

