#include "ImageTool.h"

/*
  矩形領域の明るさの平均値を求める
*/
class CalcBrightGray : public ScanRectProto
{
public:
  void Func( uint8_t* pixel )
  {
    count++;
    bright += *pixel;
  }
};
class CalcBrightRGB565 : public ScanRectProto
{
public:
  void Func( uint8_t* pixel )
  {
    count++;
    uint16_t pixel16 = *((uint16_t*)pixel);
    // RGB565形式からRGB888形式に変換
    uint8_t r = (pixel16 >> 11) & 0x1F;
    uint8_t g = (pixel16 >> 5) & 0x3F;
    uint8_t b = pixel16 & 0x1F;
    // RGB888形式の各成分を0から255の範囲にスケーリング
    uint8_t scaledR = map(r, 0, 31, 0, 255);
    uint8_t scaledG = map(g, 0, 63, 0, 255);
    uint8_t scaledB = map(b, 0, 31, 0, 255);
    // 輝度の計算
    uint8_t brightness = (scaledR + scaledG + scaledB) / 3;    // 輝度の計算
    bright += brightness;
  }
};

class DigitTool
{
private:
  ImageTool* _imageTool;
public:
  DigitTool( ImageTool& imageTool )
  {
    _imageTool = &imageTool;
  }
  //矩形領域の明るさ平均値を求める
  int RectBright( int x, int y, int w, int h )
  {
    switch( _imageTool->GetPixformat() )
    {
      case PIXFORMAT_RGB565:
      {
        CalcBrightRGB565 tool;
        _imageTool->ScanRect(x, y, w, h, tool );
        return tool.Result();
      }
      case PIXFORMAT_GRAYSCALE:
      {
        CalcBrightGray tool;
        _imageTool->ScanRect(x, y, w, h, tool );
        return tool.Result();
      }
      default:
        return -1;
    }
  }
  //矩形内の７セグ数字を求める
  int OcrDigit( int x, int y, int w, int h )
  {
    const float pixW = 167;
    const float pixH = 234;
    const int matrixCount = 7;
    struct
    {
      int posX, posY;
      int posW, posH;
    } matrix[] =
    {
      53,   0,    72, 26,   //上
      128,  35,   34, 58,   //右上
      120,  136,  32, 57,   //右下
      44,   201,  67, 29,   //下
      6,    135,  34, 55,   //左下
      15,   35,   32, 55,   //左上
      54,   99,   59, 31    //真ん中
    };
    
    const int refW = 640, refH = 480;
    int bright[matrixCount];
    for( int i = 0; i < matrixCount; i++ )
    {
      _imageTool->ConvertRect( matrix[i].posX, matrix[i].posY, matrix[i].posW, matrix[i].posH, refW, refH );
      bright[i] = RectBright( matrix[i].posX, matrix[i].posY, matrix[i].posW, matrix[i].posH );
    }

    const int digitPattern[10][matrixCount] =
    {
      1,  1,  1,  1,  1,  1,  0,  //0
      0,  1,  1,  0,  0,  0,  0,  //1
      1,  1,  0,  1,  1,  0,  1,  //2
      1,  1,  1,  1,  0,  0,  1,  //3
      0,  1,  1,  0,  0,  1,  1,  //4
      1,  0,  1,  1,  0,  1,  1,  //5
      1,  0,  1,  1,  1,  1,  1,  //6
      1,  1,  1,  0,  0,  0,  0,  //7
      1,  1,  1,  1,  1,  1,  1,  //8
      1,  1,  1,  1,  0,  1,  1   //9
    };
    int TH = 128;
    for( int digit = 0; digit < 10; digit++ )
    {
      for( int i = 0; i < matrixCount; i++ )
      {
        int bingo = 0;
        if( digitPattern[digit][i] == (bright[i] < TH ? 1 : 0) )
        {
          bingo++;
        }
        if( bingo == matrixCount )
        {
          return digit;
        }
      }
    }

    return -1;
  }
};