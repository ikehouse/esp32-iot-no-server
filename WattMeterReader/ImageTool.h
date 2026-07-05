//#include <stdint.h>

class ScanRectProto
{
public:
  int bright = 0;
  int count = 0;
  virtual void Func( uint8_t* pixel );
  int Result()
  {
    int result = bright / count;
    return result;
  }
};


class ImageTool {
private:
  uint8_t* _frame;
  int _width;
  int _height;
  pixformat_t _pixformat;
  int _bpp;

  int bpp(pixformat_t fmt) {
    switch (fmt) {
      case PIXFORMAT_RGB565:
        return 2;
      case PIXFORMAT_YUV422:
        return 2;
      case PIXFORMAT_YUV420:
        return 1.5;
      case PIXFORMAT_GRAYSCALE:
        return 1;
      case PIXFORMAT_JPEG:
        return -1;  // 圧縮フォーマットなので画素あたりのビット数は固定できない
      case PIXFORMAT_RGB888:
        return 3;
      case PIXFORMAT_RAW:
        return -1;  // RAWフォーマットなので画素あたりのビット数は画像によって異なる
      case PIXFORMAT_RGB444:
        return 3 / 2;
      case PIXFORMAT_RGB555:
        return 3 / 2;
      default:
        return -1;  // 未知のフォーマット
    }
  }
public:
  ImageTool(uint8_t* frame, int width, int height, pixformat_t pixfmt = PIXFORMAT_RGB565) {
    _frame = frame;
    _width = width;
    _height = height;
    _pixformat = pixfmt;
    _bpp = bpp(pixfmt);
  }
  pixformat_t GetPixformat()
  {
    return _pixformat;
  }
  void ScanRect( int x, int y, int w, int h, ScanRectProto& proto )
  {
    int lineBytes = _bpp * _width; 
    int offset = lineBytes * y + _bpp * x;
    for( int hh = 0; hh < h; hh++)
    {
      for( int ww = 0; ww < w; ww+=_bpp )
      {
        proto.Func( &_frame[offset+ww] );
      }
      offset += lineBytes;
    }
  }
  void ConvertRect( int& x, int& y, int& w, int& h, int refW, int refH )
  {
    float mulX = refW / _width;
    float mulY = refH / _height;
    x = (float)x * mulX;
    y = (float)y * mulY;
    w = (float)w * mulX;
    h = (float)h * mulY;
  }
};