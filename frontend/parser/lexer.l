%{
    #include <frontend/parser/yacc.h>
    #include <frontend/parser/scanner.h>
    #include <frontend/parser/location.hh>
    #include <frontend/parser/parser.h>
    #include <algorithm>
    #include <cctype>
    #include <cmath>
    #include <limits>
    #include <stdexcept>
    #include <string>

    using namespace FE;

    static location loc;
    static int eof_sent = 0;

    // YY_USER_ACTION 宏会自动插入到每个规则的代码块开头
    // 如下方的 "int"               { RETT(INT, loc) }
    // 实际上会被转换为
    // "int"               { loc.step(); loc.columns(yyleng); RETT(INT, loc) }
    // 这样就能自动更新 loc 的位置
    // yyleng 是当前匹配的字符串的长度
    #define YY_USER_ACTION      \
        loc.step();             \
        loc.columns(yyleng);

    #define yywrap() 1
    #define RETT(x, y) \
        return YaccParser::make_##x(y);

    #define TAB_WIDTH 4

    int handleTab();
    /*
     * 功能：针对包含多行内容（如多行注释、跨行字符串等）的原始文本，
     *       根据其中出现的每一个换行符('\n')来更新全局位置 loc。
     * 说明：Flex 的 YY_USER_ACTION 会自动根据匹配长度推进列号，但遇到换行时，
     *       需要显式调用 loc.lines(1); loc.step(); 来重置到新行的起始列并递增行号；
     *       该辅助函数可在需要手动扫描原串并逐字符处理时使用。
     * 参数：
     *   - s: 需要检查的原始文本片段（可能包含多个换行符）。
     * 副作用：
     *   - 对全局的 loc 执行行号递增与列位置重置（step）。
     * 典型用法：
     *   - 当你在某些规则中选择“整体读入，再手动拆解”并希望精确还原位置信息时。
     */
    static inline void adjustLocationForMultiline(const std::string& s)
    {
        // Update location for multi-line comments or strings
        for (char ch : s)
        {
            if (ch == '\n')
            {
                loc.lines(1);
                loc.step();
            }
        }
    }
    long long convertToInt(const char* str, const char end, bool& isLongLong);
    float convertToFloatDec(const char* str);
    float convertToFloatHex(const char* str);
%}

%option c++
%option noyywrap
%option yyclass="Scanner"
%option prefix="Yacc_"
%option nounput noinput nodefault

%x COMMENT

%%

%{
/*
在词法分析中，你需要重点考虑result的四种类型，分别为int_token, float_token, string_token, symbol_token。
之所以要定义这四种类型，是因为我们只返回这个token的类型是不够的，我们还需要知道这个token的属性。
例如我们需要知道INT_CONST具体的值是多少。
如果你需要其它 token，需要先到 yacc.y 中定义 token，然后在这里实现。

TODO(Lab1)：参考SysY2022的定义，实现更多的词法，如浮点数、十六进制/八进制数等
*/
%}

\n                  { loc.lines(yyleng); loc.step(); }
[ \f\r\v]+        { /* skip */ }
[\t]                { loc.columns(handleTab()); }

"//".*              { /* single-line */ }
"/*"                { BEGIN(COMMENT); }
<COMMENT>"*/"       { BEGIN(INITIAL); }
<COMMENT>\n          { loc.lines(1); loc.step(); }
<COMMENT>.           { /* eat */ }

"if"                 { RETT(IF, loc); }
"else"               { RETT(ELSE, loc); }
"for"                { RETT(FOR, loc); }
"while"              { RETT(WHILE, loc); }
"continue"           { RETT(CONTINUE, loc); }
"break"              { RETT(BREAK, loc); }
"switch"             { RETT(SWITCH, loc); }
"case"               { RETT(CASE, loc); }
"goto"               { RETT(GOTO, loc); }
"do"                 { RETT(DO, loc); }
"return"             { RETT(RETURN, loc); }
"const"              { RETT(CONST, loc); }
"int"                { RETT(INT, loc); }
"float"              { RETT(FLOAT, loc); }
"void"               { RETT(VOID, loc); }

"=="                 { RETT(EQ, loc); }
"!="                 { RETT(NE, loc); }
"<="                 { RETT(LE, loc); }
">="                 { RETT(GE, loc); }
"&&"                 { RETT(LOGICAL_AND, loc); }
"||"                 { RETT(LOGICAL_OR, loc); }
"!"                  { RETT(NOT, loc); }

"="                  { RETT(ASSIGN, loc); }
"+"                  { RETT(PLUS, loc); }
"-"                  { RETT(MINUS, loc); }
"*"                  { RETT(STAR, loc); }
"/"                  { RETT(SLASH, loc); }
"%"                  { RETT(PERCENT, loc); }
"<"                  { RETT(LT, loc); }
">"                  { RETT(GT, loc); }
";"                  { RETT(SEMICOLON, loc); }
","                  { RETT(COMMA, loc); }
"("                  { RETT(LPAREN, loc); }
")"                  { RETT(RPAREN, loc); }
"["                  { RETT(LBRACKET, loc); }
"]"                  { RETT(RBRACKET, loc); }
"{"                  { RETT(LBRACE, loc); }
"}"                  { RETT(RBRACE, loc); }

\"([^\"\\\n]|\\.)*\" {
    std::string s(yytext, yyleng);
    if (s.size() >= 2) s = s.substr(1, s.size() - 2);
    return YaccParser::make_STR_CONST(s, loc);
}

0[xX][0-9a-fA-F]+(\.[0-9a-fA-F]*)?[pP][+-]?[0-9]+ {
    try { float v = convertToFloatHex(yytext); return YaccParser::make_FLOAT_CONST(v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}
0[xX][0-9a-fA-F]*\.[0-9a-fA-F]+[pP][+-]?[0-9]+ {
    try { float v = convertToFloatHex(yytext); return YaccParser::make_FLOAT_CONST(v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}

[0-9]+\.[0-9]*([eE][+-]?[0-9]+)? {
    try { float v = convertToFloatDec(yytext); return YaccParser::make_FLOAT_CONST(v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}
\.[0-9]+([eE][+-]?[0-9]+)? {
    try { float v = convertToFloatDec(yytext); return YaccParser::make_FLOAT_CONST(v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}
[0-9]+[eE][+-]?[0-9]+ {
    try { float v = convertToFloatDec(yytext); return YaccParser::make_FLOAT_CONST(v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}

0[xX][0-9a-fA-F]+ {
    try { bool isLL=false; long long v = convertToInt(yytext, '\0', isLL); if (isLL) return YaccParser::make_LL_CONST(v, loc); return YaccParser::make_INT_CONST((int)v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}
0[0-7]+ {
    try { bool isLL=false; long long v = convertToInt(yytext, '\0', isLL); if (isLL) return YaccParser::make_LL_CONST(v, loc); return YaccParser::make_INT_CONST((int)v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}
0 { return YaccParser::make_INT_CONST(0, loc); }
[1-9][0-9]* {
    try { bool isLL=false; long long v = convertToInt(yytext, '\0', isLL); if (isLL) return YaccParser::make_LL_CONST(v, loc); return YaccParser::make_INT_CONST((int)v, loc); }
    catch (...) { return YaccParser::make_ERR_TOKEN(std::string(yytext), loc); }
}

"/*""*/" {
    //TODO(Lab1)：实现多行注释的处理，包括修改上方的匹配规则
}

[A-Za-z_][A-Za-z0-9_]* { return YaccParser::make_IDENT(std::string(yytext), loc); }

. { return YaccParser::make_ERR_TOKEN(std::string(yytext, yyleng), loc); }

<<EOF>> {
    if (!eof_sent)
    {
        eof_sent = 1;
        RETT(END, loc);
    }
    // 对 C++ skeleton，EOF 使用默认构造的 symbol_type 表示
    return YaccParser::symbol_type();
}


%%

/*
 * 函数：handleTab
 * 作用：根据当前位置（loc.begin.column）计算制表符 '\t' 所应推进的列数，
 *       从而将列号对齐到固定的制表宽度（TAB_WIDTH）。
 * 规则：
 *   - 列号从 1 开始计数；
 *   - TAB_WIDTH=4 时，列号应对齐到 1,5,9,13,... 这些位置；
 *   - 返回值为“需要额外前进的列数-1”，供 loc.columns(...) 使用；
 * 示例：
 *   - 当前列为 2（" \t"），则应推进到 5，返回 3；
 *   - 当前列为 4（"   \t"），应推进到 5，返回 1；
 *   - 当前列已位于 1,5,9,... 时（"    \t"），应推进 TAB_WIDTH，返回 4。
 * 返回：应前进的列数（供 columns 调用）。
 */
int handleTab()
{
    // 该函数用于处理制表符，根据当前位置计算制表符应占用的列数
    // 如，在TAB_WIDTH为4的情况下：
    // 对于" \t"，则会对 '\t' 返回 3
    // 对于"   \t"，则会对 '\t' 返回 1
    // 对于"    \t"，则会对 '\t' 返回 4

    int& c = loc.begin.column;
    return TAB_WIDTH - ((c - 1) % TAB_WIDTH) - 1;
}

long long convertToInt(const char* str, const char end, bool& isLongLong)
{
    // 该函数用于将字符串转换为整数，能正确处理格式无误的十进制、十六进制和八进制整数
    // 接受一个 isLongLong 引用参数，用于指示结果是否超出 int 范围

    int         base       = 10;
    long long   result     = 0;
    int         isNegative = 0;
    const char* ptr        = str;
    static int  zeroOffset = '0';
    static int  aOffset    = 'a' - 10;
    static int  AOffset    = 'A' - 10;
    int*        offset     = NULL;
    isLongLong             = false;

    if (*ptr == '-')
    {
        isNegative = 1;
        ++ptr;
    }
    else if (*ptr == '+') { ++ptr; }

    if (ptr[0] == '0' && (ptr[1] == 'x' || ptr[1] == 'X'))
    {
        base = 16;
        ptr += 2;
    }
    else if (ptr[0] == '0')
    {
        base = 8;
        ptr += 1;
    }

    while (*ptr != end)
    {
        int value = 0;

        if (base == 16)
        {
            if (*ptr >= '0' && *ptr <= '9')
                offset = &zeroOffset;
            else if (*ptr >= 'a' && *ptr <= 'f')
                offset = &aOffset;
            else if (*ptr >= 'A' && *ptr <= 'F')
                offset = &AOffset;
        }
        else { offset = &zeroOffset; }

        value  = *ptr - *offset;
        result = result * base + value;
        ++ptr;
    }

    if (isNegative) result = -result;

    if (result > std::numeric_limits<int>::max() || result < std::numeric_limits<int>::min())
    {
        isLongLong = true;
        if (result > std::numeric_limits<long long>::max() || result < std::numeric_limits<long long>::min())
        {
            throw std::out_of_range(str + std::string(" overflow or underflow for long long"));
        }
    }

    return result;
}

float convertToFloatDec(const char* str)
{
    // 该函数用于将字符串转换为浮点数，能正确处理格式无误的十进制浮点数

    const char* head = str;
    if (str == NULL) { return 0.0f; }

    int sign = 1;
    if (*str == '-')
    {
        sign = -1;
        str++;
    }
    else if (*str == '+') { str++; }

    double integerPart = 0.0;
    while (isdigit(*str))
    {
        integerPart = integerPart * 10 + (*str - '0');
        str++;
    }

    double fractionPart = 0.0;
    if (*str == '.')
    {
        str++;
        double divisor = 10.0;
        while (isdigit(*str))
        {
            fractionPart += (*str - '0') / divisor;
            divisor *= 10.0;
            str++;
        }
    }

    double value = integerPart + fractionPart;

    if (*str == 'e' || *str == 'E')
    {
        str++;
        int expSign = 1;
        if (*str == '-')
        {
            expSign = -1;
            str++;
        }
        else if (*str == '+') { str++; }

        int exponent = 0;
        while (isdigit(*str))
        {
            exponent = exponent * 10 + (*str - '0');
            str++;
        }

        value *= pow(10, expSign * exponent);
    }

    value = sign * value;

    if (value > std::numeric_limits<float>::max() || value < -std::numeric_limits<float>::max())
    {
        throw std::out_of_range(
            head + ((value > std::numeric_limits<float>::max()) ? std::string(" overflow") : std::string(" underflow")));
    }

    return static_cast<float>(value);
}

float convertToFloatHex(const char* str)
{
    // 该函数用于将字符串转换为浮点数，能正确处理格式无误的十六进制浮点数

    const char* head = str;
    if (str == NULL) { return 0.0f; }

    int sign = 1;
    if (*str == '-')
    {
        sign = -1;
        str++;
    }
    else if (*str == '+') { str++; }

    if (*str == '0' && (*(str + 1) == 'x' || *(str + 1) == 'X')) { str += 2; }

    unsigned long long integerPart = 0;
    while (isxdigit(*str))
    {
        int digit = 0;
        if (isdigit(*str)) { digit = (*str - '0'); }
        else if (*str >= 'a' && *str <= 'f') { digit = (*str - 'a' + 10); }
        else if (*str >= 'A' && *str <= 'F') { digit = (*str - 'A' + 10); }
        integerPart = integerPart * 16 + digit;
        str++;
    }

    double fractionPart = 0.0;
    if (*str == '.')
    {
        str++;
        unsigned long long numerator   = 0;
        unsigned long long denominator = 1;
        while (isxdigit(*str))
        {
            int digit = 0;
            if (isdigit(*str)) { digit = (*str - '0'); }
            else if (*str >= 'a' && *str <= 'f') { digit = (*str - 'a' + 10); }
            else if (*str >= 'A' && *str <= 'F') { digit = (*str - 'A' + 10); }
            numerator = numerator * 16 + digit;
            denominator *= 16;
            str++;
        }
        fractionPart = (double)numerator / (double)denominator;
    }

    double value = (double)integerPart + fractionPart;

    if (*str == 'p' || *str == 'P')
    {
        str++;
        int expSign = 1;
        if (*str == '-')
        {
            expSign = -1;
            str++;
        }
        else if (*str == '+') { str++; }

        int exponent = 0;
        while (isdigit(*str))
        {
            exponent = exponent * 10 + (*str - '0');
            str++;
        }

        value *= pow(2, expSign * exponent);
    }

    value = sign * value;

    if (value > std::numeric_limits<float>::max() || value < -std::numeric_limits<float>::max())
    {
        throw std::out_of_range(
            head + ((value > std::numeric_limits<float>::max()) ? std::string(" overflow") : std::string(" underflow")));
    }

    return static_cast<float>(value);
}