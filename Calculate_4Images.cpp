#include "Calculate_4Images.h"
#include "Data.h"

#include <QtConcurrent>

void Calculate_4Images::Start(QImage New_Image)
{
    if(!New_Image.isNull() && New_Image.width()>0)
    {
        //qDebug()<<"start:"<<QTime::currentTime();
        Busy_Statue_Flip();
        QImage I0 = Algorithm_Get_I0123(New_Image,1, 1);
        QImage I45 = Algorithm_Get_I0123(New_Image,0, 1);
        QImage I90 = Algorithm_Get_I0123(New_Image,0, 0);
        QImage I135 = Algorithm_Get_I0123(New_Image,1, 0);
        QVector<int> S1 = Algorithm_compute(I0,I90);
        QVector<int> S2 = Algorithm_compute(I45,I135);
        mutex.lock();
        Origin = New_Image.scaled(1000, 760, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        S0 = Algorithm_compute_S0(I0, I90);
        AOP = Algorithm_compute_AOP(S1,S2,S0.height(),S0.width()).scaled(1000, 760, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        DOLP = Algorithm_compute_DOP(S0,S1,S2).scaled(1000, 760, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        S0.scaled(1000, 760, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        tI0 = I0;
        tI45 = I45;
        tI90 = I90;
        tI135 = I135;
        mutex.unlock();
        emit Finish();
        Busy_Statue_Flip();
        //qDebug()<<"end:"<<QTime::currentTime();
    }
}

QImage Calculate_4Images::Algorithm_compute_AOP(const QVector<int>& S1, const QVector<int>& S2,int Height, int Width)
{
    //qDebug()<<"AOP_start:"<<QTime::currentTime();
    //long long int t = QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000;
    //count++;
    QImage AOP(Width, Height, QImage::Format_Grayscale8);
    uchar* dstBits = AOP.bits();
    const int stride = AOP.bytesPerLine();
    QVector<int> lineIndices;
    lineIndices.reserve(Height);
    for (int y = 0; y < Height; ++y)
    {
        lineIndices.append(y);
    }
    QtConcurrent::blockingMap(lineIndices, [&](int y) {
        uchar* dstLine = dstBits + y * stride;
        const int rowOffset = y * Width;
        for (int x = 0; x < Width; ++x)
        {
            int s1 = S1[rowOffset + x];
            int s2 = S2[rowOffset + x];
            // 计算AOP角度 (范围 [-90,90])
            double angle = 45.0;
            if(s1)
            {
                angle = 0.5 * Arctan3(static_cast<double>(s2), static_cast<double>(s1)) * 180.0 / M_PI;
            }
            // 映射到 [0,255]
            int gray = static_cast<int>((angle + 90.0) / 180.0 * 255.0);
            gray = qBound(0, gray, 255);
            dstLine[x] = static_cast<uchar>(gray);
        }
    });
    //sum_t += QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000-t;
    //qDebug()<<"T:"<<sum_t<<"C:"<<count;
    //qDebug()<<"AOP_end:"<<QTime::currentTime();
    return AOP;
}

QImage Calculate_4Images::Algorithm_compute_DOP(const QImage& S0, const QVector<int>& S1, const QVector<int>& S2)
{
    //long long int t = QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000;
    //count++;
    //qDebug()<<"DOP_start:"<<QTime::currentTime();
    const int Height = S0.height();
    const int Width  = S0.width();
    QImage DOP(Width, Height, QImage::Format_Grayscale8);
    const uchar* bitsS0 = S0.bits();
    uchar* dstBits = DOP.bits();
    const int strideS0 = S0.bytesPerLine();
    const int strideDOP = DOP.bytesPerLine();
    QVector<int> lineIndices;
    lineIndices.reserve(Height);
    for (int y = 0; y < Height; ++y)
    {
        lineIndices.append(y);
    }
    QtConcurrent::blockingMap(lineIndices, [&](int y) {
        const uchar* srcLine = bitsS0 + y * strideS0;
        uchar* dstLine = dstBits + y * strideDOP;
        const int rowOffset = y * Width;
        for (int x = 0; x < Width; ++x)
        {
            int s1 = S1[rowOffset + x];
            int s2 = S2[rowOffset + x];
            int s0 = static_cast<int>(srcLine[x]);
            double DOLP_math = 0.0;
            if (s0 > 0)
            {
                DOLP_math = std::hypot(static_cast<double>(s1), static_cast<double>(s2)) / s0;
            }
            int gray = static_cast<int>(DOLP_math * 255.0);
            dstLine[x] = static_cast<uchar>(qBound(0, gray, 255));
        }
    });
    //sum_t += QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000-t;
    //qDebug()<<"T:"<<sum_t<<"C:"<<count;
    //qDebug()<<"DOP_end:"<<QTime::currentTime();
    return DOP;
}

QImage Calculate_4Images::Algorithm_compute_S0(const QImage& I0, const QImage& I90)
{
    //long long int t = QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000;
    //count++;
    //qDebug()<<"S0_start:"<<QTime::currentTime();
    int Height = I0.height();
    int Width = I0.width();
    QImage S0(Width,Height,QImage::QImage::Format_Grayscale8);
    const uchar* bits0 = I0.bits();
    const uchar* bits90 = I90.bits();
    uchar* dstBits = S0.bits();
    const int stride0 = I0.bytesPerLine();
    const int stride90 = I90.bytesPerLine();
    const int strideS0 = S0.bytesPerLine();
    QVector<int>lineIndices;
    lineIndices.reserve(Height);
    for(int i = 0; i<Height;i++)
    {
        lineIndices.append(i);
    }
    QtConcurrent::blockingMap(lineIndices,[&](int i)
    {
        const uchar* line_I0 = bits0+i*stride0;
        const uchar* line_I90 = bits90+i*stride90;
        uchar* dst = dstBits+i*strideS0;
        for(int j=0;j<Width;j++)
        {
            dst[j] = (line_I0[j]+line_I90[j])/2;
        }
    });
    //sum_t += QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000-t;
    //qDebug()<<"T:"<<sum_t<<"C:"<<count;
    //qDebug()<<"S0_end:"<<QTime::currentTime();
    return S0;
}

QVector<int> Calculate_4Images::Algorithm_compute(const QImage& I0, const QImage& I90)
{
    long long int t = QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000;
    count++;
    //qDebug()<<"S1_start:"<<QTime::currentTime();
    int Height = I0.height();
    int Width = I0.width();
    QVector<int> S1(Height*Width);
    const uchar* bits0 = I0.bits();
    const uchar* bits90 = I90.bits();
    const int stride0 = I0.bytesPerLine();
    const int stride90 = I90.bytesPerLine();
    QVector<int> lineIndices;
    lineIndices.reserve(Height);
    for (int i = 0; i < Height; ++i)
    {
        lineIndices.append(i);
    }
    QtConcurrent::blockingMap(lineIndices, [&](int i) {
        const uchar* line0 = bits0 + i * stride0;
        const uchar* line90 = bits90 + i * stride90;
        int* dst = S1.data() + i * Width;
        for (int j = 0; j < Width; ++j)
        {
            dst[j] = static_cast<int>(line0[j]) - static_cast<int>(line90[j]);
        }
    });
    sum_t += QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000-t;
    qDebug()<<"T:"<<sum_t<<"C:"<<count;
    //qDebug()<<"S1_end:"<<QTime::currentTime();
    return S1;
}

QImage Calculate_4Images::Algorithm_Get_I0123(const QImage& Original_Image, int offset_x, int offset_y)
{
    //long long int t = QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000;
    //count++;
    //qDebug()<<"Algorithm_start:"<<QTime::currentTime();
    int Height = Original_Image.height();
    int Width = Original_Image.width();
    int New_Height = Height/2;
    int New_Width = Width/2;
    QImage I0(New_Width,New_Height,QImage::QImage::Format_Grayscale8);
    const uchar* srcBits = Original_Image.bits();
    uchar* dstBits = I0.bits();
    const int srcBytesPerLine = Original_Image.bytesPerLine();
    const int dstBytesPerLine = I0.bytesPerLine();
    // 构造所有偶数行索引（从 offset_y 开始）
    QVector<int> lineIndices;
    for (int i = offset_y; i < Height; i += 2)
    {
        lineIndices.append(i);
    }
    // 并行处理行
    QtConcurrent::blockingMap(lineIndices, [&](int i) {
        const uchar* srcLine = srcBits + i * srcBytesPerLine;
        uchar* dstLine = dstBits + (i >> 1) * dstBytesPerLine;

        for (int j = offset_x; j < Width; j += 2)
        {
            dstLine[j >> 1] = srcLine[j];
        }
    });
    //sum_t += QTime::currentTime().msec()+QTime::currentTime().second()*1000+QTime::currentTime().minute()*60*1000-t;
    //qDebug()<<"T:"<<sum_t<<"C:"<<count;
    //qDebug()<<"Algorithm_end:"<<QTime::currentTime();
    return I0;
}

void Calculate_4Images::Busy_Statue_Flip()
{
    busy = !busy;
}

double Calculate_4Images::Arctan3(int s2, int s1)
{
    double Angle = 0;
    double Base = 0;
    if(abs(s1)>abs(s2))
    {
        Base = LUT[abs(s2)][abs(s1)];
    }
    else
    {
        Base = M_PI_2 - LUT[abs(s1)][abs(s2)];
    }
    if (s1 >= 0 && s2 >= 0)
    {
        Angle = Base;
    }
    if (s1 <  0 && s2 >= 0)
    {
        Angle = M_PI - Base;
    }
    if (s1 <  0 && s2 <  0)
    {
        Angle = Base - M_PI;
    }
    if (s1 >= 0 && s2 <  0)
    {
        Angle = - Base;
    }
    return Angle;
}

double Calculate_4Images::Arctan2(double s2, double s1)
{
    if(!s1)
    {
        return (s2>0?M_PI/2:-M_PI/2);
    }
    else if(!s2)
    {
        return (s1>0?0:M_PI);
    }
    else
    {
        int index = Bisection_Method(0,63,s2/s1);
        return Interpolation(index, s1, s2);
    }
}

int Calculate_4Images::Bisection_Method(int bottom, int top, double value)
{
    if(top - bottom==1)
    {
        return bottom;
    }
    else if(value > Funcy[(top+bottom)/2])
    {
        return Bisection_Method((top+bottom)/2,top,value);
    }
    else if(value < Funcy[(top+bottom)/2])
    {
        return Bisection_Method(bottom,(top+bottom)/2,value);
    }
    else
    {
        return ((top+bottom)/2);
    }
}

double Calculate_4Images::Interpolation(int index, double s1, double s2)
{
    double y_n0 = Funcy[index];
    double y_n1 = Funcy[index+1];
    double x_n0 = Funcx[index];
    double x_n1 = Funcx[index+1];
    double value = x_n0 + (x_n1 - x_n0)/(y_n1 - y_n0)*(s2/s1-y_n0);
    if(s1<0 && s2<0)
    {
        value = value - M_PI;
    }
    else if(s1>0 && s2<0)
    {
        value = -value;
    }
    else if(s1<0 && s2>0)
    {
        value = M_PI - value;
    }
    return value;
}

