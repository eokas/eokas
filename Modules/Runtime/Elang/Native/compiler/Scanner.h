#ifndef _EOKAS_SCANNER_H_
#define _EOKAS_SCANNER_H_

#include <Base/Main.h>
#include "../common/SourceMap.h"

namespace eokas
{
#ifdef TRUE
#undef TRUE
#endif

#ifdef FALSE
#undef FALSE
#endif

#ifdef VOID
#undef VOID
#endif
    
    struct Token
    {
        enum TokenType
        {
            VAR,
            VAL,
            MODULE,
            IMPORT,
            EXPORT,
            PROC,
            FUNC,
            STRUCT,
            CLASS,
            ENUM,
            IF,
            ELSE,
            BREAK,
            CONTINUE,
            RETURN,
            VOID,
            TRUE,
            FALSE,
            CASE,
            DEFAULT,
            FOR,
            META,
            SCHEMA,
            SELF,
            SWITCH,
            THIS,
            WHILE,
            MAKE,
            DROP,
            COMMA,
            SEMICOLON,
            COLON,
            QUESTION,
            AT,
            ADD,
            SUB,
            MUL,
            DIV,
            MOD,
            XOR,
            FLIP,
            LRB,
            RRB,
            LSB,
            RSB,
            LCB,
            RCB,
            AND,
            AND2,
            OR,
            OR2,
            ASSIGN,
            EQ,
            NOT,
            NE,
            GT,
            GE,
            LT,
            LE,
            SHIFT_L,
            SHIFT_R,
            ARROW,
            DOT,
            INT_B,
            INT_X,
            INT_D,
            FLOAT,
            CHAR,
            STRING,
            ID,
            EOS,
            COUNT,
            UNKNOWN
        };
        
        constexpr static const char* const NAMES[COUNT] = {
            "var", "val", "module", "import", "export", "proc", "func", "struct", "class", "enum", "if", "else", "break", "continue", "return", "void", "true", "false",
            "case", "default", "for", "meta", "schema", "self", "switch", "this", "while", "make", "drop", ",", ";", ":", "?", "@", "+", "-", "*", "/", "%", "^", "~", "(", ")", "[", "]", "{", "}",
            "&", "&&", "|", "||", "=", "==", "!", "!=", ">", ">=", "<", "<=", "|<", "|>", "->", ".", "<b-int>", "<x-int>", "<d-int>", "<float>", "<char>", "<string>", "<identifier>", "<eos>"};

        static_assert(sizeof(NAMES) / sizeof(NAMES[0]) == COUNT, "token NAMES[] must stay in lockstep with TokenType");
        
        TokenType type;
        String value;
        SourcePos start = {};
        SourcePos end = {};
        
        Token();
        
        const char* const name() const;
        
        bool infer(TokenType defaultType);
        
        void clear();
        
        static bool isIdentifier(const String& s);
    };
    
    class Scanner
    {
    public:
        Scanner();
        
        virtual ~Scanner();
    
    public:
        void ready(const char* source);
        
        void clear();
        
        const char* source();
        
        void nextToken();
        
        Token& token();
        
        Token& lookAheadToken();
        
        int line();
        
        int column();

        struct Checkpoint
        {
            const char* position;
            char current;
            Token token;
            Token lookAheadToken;
            int line;
            int column;
        };

        Checkpoint checkpoint() const;
        void restore(const Checkpoint& cp);
    
    private:
        void scan();
        
        void scanNumber();
        
        void scanChar();
        bool scanCharUTF8();
        
        void scanString(char delimiter);
        
        void scanIdentifier();
        
        void scanLineComment();
        
        bool scanSectionComment();
        
        void newLine();
        
        void readChar();
        
        void saveChar(char c);
        
        void saveAndReadChar();
        
        bool checkChar(const char* charset);

        void markTokenStart();
        void completeToken();
    
    private:
        const char* mSource;
        const char* mPosition;
        char mCurrent;
        Token mToken;
        Token mLookAheadToken;
        int mLine;
        int mColumn;
        int mTokenStartLine = 0;
        int mTokenStartColumn = 0;
    };
}

#endif//_EOKAS_SCANNER_H_
