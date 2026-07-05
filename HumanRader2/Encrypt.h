typedef struct
{
  int idx1;
  int idx2;
} Pair;

uint32_t xorshift(int len){
    static uint32_t x = 123456789;
    static uint32_t y = 362436069;
    static uint32_t z = 521288629;
    static uint32_t w = 88675123;
    uint32_t t;
    t = x ^ (x<<11);
    x = y; y = z; z = w;
    w ^= t ^ (t>>8) ^ (w>>19);
    return w % len;
}

class Encrypt
{
private:
  const int seed = 0; //20201021;
  Pair pair[512];
  
public:
  void MakePair(int len)
  {
    for( int i = 0; i < len*2; i++ )
    {
      pair[i].idx1 = xorshift( len );
      pair[i].idx2 = xorshift( len );
    }
  }
  static void Swap( String& s, int idx1, int idx2 )
  {
      char c1 = s.charAt(idx1);
      char c2 = s.charAt(idx2);
      s.setCharAt( idx1, c2 );
      s.setCharAt( idx2, c1 );
  }
  String Code( String& original )
  {
    String copy = original;
    int len = copy.length();
    for( int i = 0; i < len*2; i++ )
    {
      Swap( copy, pair[i].idx1, pair[i].idx2 );
    }
    return copy;
  }
  String Decode( String& copy )
  {
    String dec = copy;
    int len = copy.length();
    for( int i = len*2-1; i >= 0; i-- )
    {
      Swap( dec, pair[i].idx1, pair[i].idx2 );
    }
    return dec;
  }
};
