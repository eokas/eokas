#ifndef _EOKAS_SCANNER_H_
#define _EOKAS_SCANNER_H_

#include <Base/Main.h>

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
    
    struct token_t
    {
        enum token_type
        {
            VAR,
            VAL,
            MODULE,
            IMPORT,
            EXPORT,
            PROC,
            FUNC,
            STRUCT,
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
            DO,
            FOR,
            META,
            SCHEMA,
            SELF,
            SWITCH,
            THIS,
            WHILE,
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
            STRING,
            ID,
            EOS,
            COUNT,
            UNKNOWN
        };
        
        constexpr static const char* const names[COUNT] = {
            "var", "val", "module", "import", "export", "proc", "func", "struct", "enum", "if", "else", "break", "continue", "return", "void", "true", "false",
            "case", "default", "do", "for", "meta", "schema", "self", "switch", "this", "while", ",", ";", ":", "?", "@", "+", "-", "*", "/", "%", "^", "~", "(", ")", "[", "]", "{", "}",
            "&", "&&", "|", "||", "=", "==", "!", "!=", ">", ">=", "<", "<=", "|<", "|>", "->", ".", "<b-int>", "<x-int>", "<d-int>", "<float>", "<string>", "<identifier>", "<eos>"};

        static_assert(sizeof(names) / sizeof(names[0]) == COUNT, "token names[] must stay in lockstep with token_type");
        
        token_type type;
        String value;
        
        token_t();
        
        const char* const name() const;
        
        bool infer(token_type default_type);
        
        void clear();
    };
    
    class scanner_t
    {
    public:
        scanner_t();
        
        virtual ~scanner_t();
    
    public:
        void ready(const char* source);
        
        void clear();
        
        const char* source();
        
        void next_token();
        
        token_t& token();
        
        token_t& look_ahead_token();
        
        int line();
        
        int column();

        struct checkpoint_t
        {
            const char* position;
            char current;
            token_t token;
            token_t look_ahead_token;
            int line;
            int column;
        };

        checkpoint_t checkpoint() const;
        void restore(const checkpoint_t& cp);
    
    private:
        void scan();
        
        void scan_number();
        
        void scan_string(char delimiter);
        
        void scan_identifier();
        
        void scan_line_comment();
        
        void scan_section_comment();
        
        void new_line();
        
        void read_char();
        
        void save_char(char c);
        
        void save_and_read_char();
        
        bool check_char(const char* charset);
    
    private:
        const char* m_source;
        const char* m_position;
        char m_current;
        token_t m_token;
        token_t m_look_ahead_token;
        int m_line;
        int m_column;
    };
}

#endif//_EOKAS_SCANNER_H_
