class JsonHelper
{
private:
    String line;
public:
    JsonHelper Clear()
    {
        line = "";
        return *this;
    }
    String Result(bool addRN=true)
    {
        String rn;
        if( addRN )
        {
            rn = "\r\n";
        } 
        return String("{ ") + line + String(" }")+ rn;
    }
    JsonHelper Add( const char* label, const char* value, bool isString=true)
    {
        if( line.length() != 0 )
        {
            line += ", ";
        }
        line += "\""+String(label)+"\": ";
        if( isString )
        {
            line += "\""+String(value)+"\"";
        }
        else
        {
            line += String(value);
        }
        return *this;
    }
    JsonHelper Add( const char* label, String& value)
    {
        return Add( label, value.c_str() );
    }
    JsonHelper Add( const char* label, int value )
    {
        return Add( label, String(value).c_str(), false );
    }
    JsonHelper Add( const char* label, float value, int digits = 1 )
    {
        return Add( label, String(value, digits).c_str(), false );
    }
    JsonHelper Add( const char* label, bool value )
    {
        return Add( label, value ? "true" : "false", false );
    }
};
