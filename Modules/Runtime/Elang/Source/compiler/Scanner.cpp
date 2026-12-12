#include "Scanner.h"

namespace eokas
{
    Token::Token()
        : type(UNKNOWN), value()
    {
    }
    
    const char* const Token::name() const
    {
        if (type < COUNT)
            return NAMES[type];
        return nullptr;
    }
    
    bool Token::infer(TokenType defaultType)
    {
        bool found = false;
        int count = (int) (Token::COUNT);
        for (int i = 0; i < count; i++)
        {
            if (this->value == Token::NAMES[i])
            {
                this->type = (Token::TokenType) i;
                found = true;
                break;
            }
        }
        if (!found)
        {
            this->type = defaultType;
        }
        return found;
    }
    
    void Token::clear()
    {
        this->type = Token::UNKNOWN;
        this->value = "";
    }
    
    bool Token::isIdentifier(const String& s)
    {
        if (s.isEmpty() || !_ascii_is_alpha_(s.at(0)))
            return false;
        for (size_t i = 1; i < s.length(); i++)
        {
            if (!_ascii_is_alpha_number_(s.at(i)))
                return false;
        }
        Token t;
        t.value = s;
        t.infer(Token::ID);
        return t.type == Token::ID;
    }
    
    Scanner::Scanner()
        : mSource(nullptr), mPosition(nullptr), mCurrent(0), mToken(), mLookAheadToken(), mLine(0), mColumn(0)
    {
    }
    
    Scanner::~Scanner()
    {
        this->clear();
    }
    
    void Scanner::ready(const char* source)
    {
        this->clear();
        mSource = source;
        mPosition = source;
        this->readChar();
    }
    
    void Scanner::clear()
    {
        mSource = nullptr;
        mPosition = nullptr;
        mCurrent = 0;
        mToken.clear();
        mLookAheadToken.clear();
        mLine = 1;
        mColumn = 0;
    }
    
    const char* Scanner::source()
    {
        return mSource;
    }
    
    void Scanner::nextToken()
    {
        if (mLookAheadToken.type != Token::UNKNOWN)
        {
            mToken = mLookAheadToken;
            mLookAheadToken.clear();
        }
        else
        {
            this->scan();
        }
    }
    
    Token& Scanner::token()
    {
        return mToken;
    }
    
    Token& Scanner::lookAheadToken()
    {
        if (mLookAheadToken.type == Token::UNKNOWN)
        {
            Token tmp = mToken;
            this->scan();
            mLookAheadToken = mToken;
            mToken = tmp;
        }
        return mLookAheadToken;
    }
    
    int Scanner::line()
    {
        return mLine;
    }
    
    int Scanner::column()
    {
        return mColumn;
    }

    Scanner::Checkpoint Scanner::checkpoint() const
    {
        return { mPosition, mCurrent, mToken, mLookAheadToken, mLine, mColumn };
    }

    void Scanner::restore(const Checkpoint& cp)
    {
        mPosition = cp.position;
        mCurrent = cp.current;
        mToken = cp.token;
        mLookAheadToken = cp.lookAheadToken;
        mLine = cp.line;
        mColumn = cp.column;
    }
    
    void Scanner::scan()
    {
        mToken.clear();
        
        for (;;)
        {
            switch (mCurrent)
            {
                case '\0':
                    mToken.type = Token::EOS;
                    return;
                
                case '\n':
                case '\r':
                    this->newLine();
                    break;
                
                case ' ':
                case '\f':
                case '\t':
                case '\v': // spaces
                    this->readChar();
                    break;
                
                case '/':    // '//' '/*' '/'
                {
                    char div = mCurrent;
                    this->readChar();
                    if (mCurrent == '/') // line comment
                    {
                        this->scanLineComment();
                        break;
                    }
                    else if (mCurrent == '*') // section comment
                    {
                        if (!this->scanSectionComment())
                        {
                            mToken.type = Token::UNKNOWN;
                            return;
                        }
                        break;
                    }
                    
                    this->saveChar(div);
                    mToken.type = Token::DIV;
                    return;
                }
                
                case '&': // && or &
                    this->saveAndReadChar();
                    if (mCurrent == '&')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::AND2;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::AND;
                        return;
                    }
                
                case '|': // ||, |<, |> or |
                    this->saveAndReadChar();
                    if (mCurrent == '|')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::OR2;
                        return;
                    }
                    else if (mCurrent == '<')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::SHIFT_L;
                        return;
                    }
                    else if (mCurrent == '>')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::SHIFT_R;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::OR;
                        return;
                    }
                
                case '=': // == or =
                    this->saveAndReadChar();
                    if (mCurrent == '=')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::EQ;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::ASSIGN;
                        return;
                    }
                
                case '<': // <=, <
                    this->saveAndReadChar();
                    if (mCurrent == '=')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::LE;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::LT;
                        return;
                    }
                
                case '>': // >= or >
                    this->saveAndReadChar();
                    if (mCurrent == '=')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::GE;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::GT;
                        return;
                    }
                
                case '!': // != or !
                    this->saveAndReadChar();
                    if (mCurrent == '=')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::NE;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::NOT;
                        return;
                    }
                
                case '-': // -> or -
                    this->saveAndReadChar();
                    if (mCurrent == '>')
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::ARROW;
                        return;
                    }
                    else
                    {
                        mToken.type = Token::SUB;
                        return;
                    }
                
                case '.':
                    this->saveAndReadChar();
                    mToken.type = Token::DOT;
                    return;
                
                case ',':
                    this->saveAndReadChar();
                    mToken.type = Token::COMMA;
                    return;
                
                case ';':
                    this->saveAndReadChar();
                    mToken.type = Token::SEMICOLON;
                    return;
                
                case ':':
                    this->saveAndReadChar();
                    mToken.type = Token::COLON;
                    return;
                
                case '?':
                    this->saveAndReadChar();
                    mToken.type = Token::QUESTION;
                    return;
                
                case '@':
                    this->saveAndReadChar();
                    mToken.type = Token::AT;
                    return;
                
                case '+':
                    this->saveAndReadChar();
                    mToken.type = Token::ADD;
                    return;
                
                case '*':
                    this->saveAndReadChar();
                    mToken.type = Token::MUL;
                    return;
                
                case '%':
                    this->saveAndReadChar();
                    mToken.type = Token::MOD;
                    return;
                
                case '^':
                    this->saveAndReadChar();
                    mToken.type = Token::XOR;
                    return;
                
                case '~':
                    this->saveAndReadChar();
                    mToken.type = Token::FLIP;
                    return;
                
                case '(':
                    this->saveAndReadChar();
                    mToken.type = Token::LRB;
                    return;
                
                case ')':
                    this->saveAndReadChar();
                    mToken.type = Token::RRB;
                    return;
                
                case '[':
                    this->saveAndReadChar();
                    mToken.type = Token::LSB;
                    return;
                
                case ']':
                    this->saveAndReadChar();
                    mToken.type = Token::RSB;
                    return;
                
                case '{':
                    this->saveAndReadChar();
                    mToken.type = Token::LCB;
                    return;
                
                case '}':
                    this->saveAndReadChar();
                    mToken.type = Token::RCB;
                    return;
                
                case '0':
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    this->scanNumber();
                    return;
                
                case '\'':
                    this->scanChar();
                    return;
                case '"':
                    this->scanString(mCurrent);
                    return;
                default:
                    if (_ascii_is_alpha_(mCurrent))
                    {
                        this->scanIdentifier();
                        return;
                    }
                    else
                    {
                        this->saveAndReadChar();
                        mToken.type = Token::UNKNOWN;
                        return;
                    }
            }
        }
    }
    
    void Scanner::scanNumber()
    {
        this->saveAndReadChar();
        
        if (mCurrent == 'b' || mCurrent == 'B') // bit
        {
            this->saveAndReadChar();
            if (mCurrent != '0' && mCurrent != '1')
            {
                mToken.type = Token::UNKNOWN;
                return;
            }
            while (mCurrent == '0' || mCurrent == '1')
            {
                this->saveAndReadChar();
            }
            mToken.type = Token::INT_B;
        }
        else if (mCurrent == 'x' || mCurrent == 'X') // hex
        {
            this->saveAndReadChar();
            if (!_ascii_is_hex(mCurrent))
            {
                mToken.type = Token::UNKNOWN;
                return;
            }
            while (_ascii_is_hex(mCurrent))
            {
                this->saveAndReadChar();
            }
            mToken.type = Token::INT_X;
        }
        else // decimal
        {
            while (_ascii_is_number(mCurrent))
            {
                this->saveAndReadChar();
            }
            
            bool isFloat = false;
            
            if (mCurrent == '.')
            {
                char next = *mPosition;
                if (_ascii_is_number(next))
                {
                    this->saveAndReadChar();
                    while (_ascii_is_number(mCurrent))
                    {
                        this->saveAndReadChar();
                    }
                    isFloat = true;
                }
                else if (next == 'e' || next == 'E')
                {
                    char expNext = *(mPosition + 1);
                    if (_ascii_is_number(expNext) || expNext == '+' || expNext == '-')
                    {
                        char after = (expNext == '+' || expNext == '-') ? *(mPosition + 2) : expNext;
                        if (_ascii_is_number(after))
                        {
                            this->saveAndReadChar();
                            isFloat = true;
                        }
                    }
                }
            }
            
            if (mCurrent == 'e' || mCurrent == 'E')
            {
                char next = *mPosition;
                if (_ascii_is_number(next) || next == '+' || next == '-')
                {
                    char after = (next == '+' || next == '-') ? *(mPosition + 1) : next;
                    if (_ascii_is_number(after))
                    {
                        this->saveAndReadChar();
                        if (mCurrent == '+' || mCurrent == '-')
                        {
                            this->saveAndReadChar();
                        }
                        while (_ascii_is_number(mCurrent))
                        {
                            this->saveAndReadChar();
                        }
                        isFloat = true;
                    }
                }
            }
            
            if (mCurrent == 'f' || mCurrent == 'F')
            {
                this->saveAndReadChar();
                isFloat = true;
            }
            
            mToken.type = isFloat ? Token::FLOAT : Token::INT_D;
        }
    }
    
    bool Scanner::scanCharUTF8()
    {
        const unsigned char lead = static_cast<unsigned char>(mCurrent);
        unsigned char lo2 = 0x80;
        unsigned char hi2 = 0xBF;
        int n = 1;
        if (lead <= 0x7F)
            n = 1;
        else if (lead >= 0xC2 && lead <= 0xDF)
            n = 2;
        else if (lead == 0xE0)
        {
            n = 3;
            lo2 = 0xA0;
        }
        else if (lead >= 0xE1 && lead <= 0xEC)
            n = 3;
        else if (lead == 0xED)
        {
            n = 3;
            hi2 = 0x9F;
        }
        else if (lead >= 0xEE && lead <= 0xEF)
            n = 3;
        else if (lead == 0xF0)
        {
            n = 4;
            lo2 = 0x90;
        }
        else if (lead >= 0xF1 && lead <= 0xF3)
            n = 4;
        else if (lead == 0xF4)
        {
            n = 4;
            hi2 = 0x8F;
        }
        else
            return false;
        for (int i = 1; i < n; i++)
        {
            const unsigned char cont = static_cast<unsigned char>(mPosition[i - 1]);
            const unsigned char lo = (i == 1) ? lo2 : 0x80;
            const unsigned char hi = (i == 1) ? hi2 : 0xBF;
            if (cont < lo || cont > hi)
                return false;
        }
        for (int i = 0; i < n; i++)
            this->saveAndReadChar();
        return true;
    }

    void Scanner::scanChar()
    {
        this->readChar(); // skip opening '
        if (mCurrent == '\'' || mCurrent == '\0' || mCurrent == '\n' || mCurrent == '\r')
        {
            mToken.type = Token::UNKNOWN;
            return;
        }
        if (mCurrent == '\\')
        {
            this->readChar();
            switch (mCurrent)
            {
                case 'a':
                    this->saveChar('\a');
                    this->readChar();
                    break;
                case 'b':
                    this->saveChar('\b');
                    this->readChar();
                    break;
                case 'f':
                    this->saveChar('\f');
                    this->readChar();
                    break;
                case 'n':
                    this->saveChar('\n');
                    this->readChar();
                    break;
                case 'r':
                    this->saveChar('\r');
                    this->readChar();
                    break;
                case 't':
                    this->saveChar('\t');
                    this->readChar();
                    break;
                case 'v':
                    this->saveChar('\v');
                    this->readChar();
                    break;
                case 'x':
                    this->readChar();
                    if (!_ascii_is_hex(mCurrent))
                    {
                        mToken.type = Token::UNKNOWN;
                        return;
                    }
                    this->saveChar('\\');
                    this->saveChar('x');
                    this->saveAndReadChar();
                    if (!_ascii_is_hex(mCurrent))
                    {
                        mToken.type = Token::UNKNOWN;
                        return;
                    }
                    this->saveAndReadChar();
                    break;
                case '\\':
                case '\'':
                case '"':
                    this->saveAndReadChar();
                    break;
                default:
                    mToken.type = Token::UNKNOWN;
                    return;
            }
        }
        else
        {
            if (!this->scanCharUTF8())
            {
                mToken.type = Token::UNKNOWN;
                return;
            }
        }
        if (mCurrent != '\'')
        {
            mToken.type = Token::UNKNOWN;
            return;
        }
        this->readChar(); // skip closing '
        mToken.type = Token::CHAR;
    }

    void Scanner::scanString(char delimiter)
    {
        this->readChar();
        while (mCurrent != delimiter)
        {
            if (mCurrent == '\0')
            {
                mToken.type = Token::UNKNOWN;
                return;
            }
            else if (mCurrent == '\n' || mCurrent == '\r')
            {
                mToken.type = Token::UNKNOWN;
                return;
            }
            else if (mCurrent == '\\') // eseokas sequence
            {
                this->readChar();
                switch (mCurrent)
                {
                    case 'a':
                        this->saveChar('\a');
                        this->readChar();
                        break;
                    case 'b':
                        this->saveChar('\b');
                        this->readChar();
                        break;
                    case 'f':
                        this->saveChar('\f');
                        this->readChar();
                        break;
                    case 'n':
                        this->saveChar('\n');
                        this->readChar();
                        break;
                    case 'r':
                        this->saveChar('\r');
                        this->readChar();
                        break;
                    case 't':
                        this->saveChar('\t');
                        this->readChar();
                        break;
                    case 'v':
                        this->saveChar('\v');
                        this->readChar();
                        break;
                    case 'x': // \xFF — validate form, keep "\xHH" in the token
                        this->readChar();
                        if (!_ascii_is_hex(mCurrent))
                        {
                            mToken.type = Token::UNKNOWN;
                            return;
                        }
                        this->saveChar('\\');
                        this->saveChar('x');
                        this->saveAndReadChar();
                        if (!_ascii_is_hex(mCurrent))
                        {
                            mToken.type = Token::UNKNOWN;
                            return;
                        }
                        this->saveAndReadChar();
                        break;
                    case '\\':
                    case '\'':
                    case '"':
                        this->saveAndReadChar();
                        break;
                    default:
                        mToken.type = Token::UNKNOWN;
                        return;
                }
            }
            else
            {
                this->saveAndReadChar();
            }
        }
        this->readChar();
        mToken.type = Token::STRING;
    }
    
    void Scanner::scanIdentifier()
    {
        this->saveAndReadChar();
        while (_ascii_is_alpha_number_(mCurrent))
        {
            this->saveAndReadChar();
        }
        mToken.infer(Token::ID);
    }
    
    void Scanner::scanLineComment()
    {
        this->readChar();
        while (mCurrent != '\n' && mCurrent != '\r' && mCurrent != '\0')
            this->readChar(); // skip to end-of-line or end-of-source
    }
    
    bool Scanner::scanSectionComment()
    {
        this->readChar();
        for (;;)
        {
            switch (mCurrent)
            {
                case '\0':
                    return false;
                
                case '\n':
                case '\r':
                    this->newLine();
                    break;
                
                case '*':
                    this->readChar();
                    if (mCurrent == '/')
                    {
                        this->readChar(); // skip /
                        return true;
                    }
                    else
                    {
                        break;
                    }
                default:
                    this->readChar();
                    break;
            }
        }
    }
    
    void Scanner::newLine()
    {
        char old = mCurrent;
        this->readChar();
        if (mCurrent == '\n' || (mCurrent == '\r' && mCurrent != old))
            this->readChar();
        mLine++;
        mColumn = 0;
    }
    
    void Scanner::readChar()
    {
        mCurrent = *mPosition;
        mPosition++;
        mColumn++;
    }
    
    void Scanner::saveChar(char c)
    {
        mToken.value.append(c);
    }
    
    void Scanner::saveAndReadChar()
    {
        this->saveChar(mCurrent);
        this->readChar();
    }
    
    bool Scanner::checkChar(const char* charset)
    {
        const char* ptr = strchr(charset, mCurrent);
        return ptr != nullptr;
    }
}
