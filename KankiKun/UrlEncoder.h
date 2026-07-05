/*
 * 参考
 * https://qiita.com/dojyorin/items/07efd4a55039bcc30cb2
 */
class UrlEncoder
{
private:
  static const char encTable[16];
  static const char safeTable[128];
  static const char decTable[128];

public:
  static String UrlEncode(const char *msg)
  {
    String encoded = "";

    while (*msg != '\0')
    {
      if (safeTable[*msg])
      {
        encoded += *msg;
      }
      else
      {
        encoded += '%';
        encoded += encTable[*msg >> 0x04];
        encoded += encTable[*msg & 0x0F];
      }
      msg++;
    }

    return encoded;
  }
  static String UrlDecode(const char *msg)
  {
    char decodeBuf[128];
    char *decodeP = decodeBuf;

    while (*msg != '\0')
    {
      if (*msg == '%')
      {
        char dec1 = decTable[*(msg + 1)];
        char dec2 = decTable[*(msg + 2)];

        if (dec1 != -1 && dec2 != -1)
        {
          *decodeP = (dec1 << 4) + dec2;
          decodeP++;
        }
        msg += 3;
      }
      else
      {
        *decodeP = *msg;
        msg++;
        decodeP++;
      }
    }
    *decodeP = '\0';

    return String(decodeBuf);
    ;
  }
};

const char UrlEncoder::encTable[16] =
    {
        '0', '1', '2', '3', '4', '5', '6', '7',
        '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
const char UrlEncoder::safeTable[128] =
    {
        //      0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
        /* 0 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        /* 1 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        /* 2 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        /* 3 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
        /* 4 */ 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        /* 5 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
        /* 6 */ 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        /* 7 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0};

static const char NI = (char)-1; //(char)-1の代わり
const char UrlEncoder::decTable[128] =
    {
        //       0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
        /* 0 */ NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 1 */ NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 2 */ NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 3 */ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, NI, NI, NI, NI, NI, NI,
        /* 4 */ NI, 10, 11, 12, 13, 14, 15, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 5 */ NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 6 */ NI, 10, 11, 12, 13, 14, 15, NI, NI, NI, NI, NI, NI, NI, NI, NI,
        /* 7 */ NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI, NI};
