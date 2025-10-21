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

[A-Za-z_][A-Za-z0-9_]* { return YaccParser::make_IDENT(std::string(yytext), loc); }

. { return YaccParser::make_ERR_TOKEN(std::string(yytext, yyleng), loc); }

<<EOF>> { RETT(END, loc); }

%%

int handleTab()
{
    int& c = loc.begin.column;
    return TAB_WIDTH - ((c - 1) % TAB_WIDTH) - 1;
}

long long convertToInt(const char* str, const char end, bool& isLongLong)
{
    int         base       = 10;
    long long   result     = 0;
    bool        isNegative = false;
    const char* ptr        = str;

    isLongLong = false;

    if (*ptr == '-') { isNegative = true; ++ptr; }
    else if (*ptr == '+') { ++ptr; }

    if (ptr[0] == '0' && (ptr[1] == 'x' || ptr[1] == 'X')) { base = 16; ptr += 2; }
    else if (ptr[0] == '0' && std::isdigit(ptr[1])) { base = 8; ptr += 1; }

    while (*ptr != end && *ptr != '\0')
    {
        int digit = 0;
        if (base == 16)
        {
            if (*ptr >= '0' && *ptr <= '9') digit = *ptr - '0';
            else if (*ptr >= 'a' && *ptr <= 'f') digit = *ptr - 'a' + 10;
            else if (*ptr >= 'A' && *ptr <= 'F') digit = *ptr - 'A' + 10;
            else break;
        }
        else
        {
            if (!std::isdigit(*ptr)) break;
            digit = *ptr - '0';
        }
        result = result * base + digit;
        ++ptr;
    }

    if (isNegative) result = -result;

    if (result > std::numeric_limits<int>::max() || result < std::numeric_limits<int>::min())
    {
        isLongLong = true;
    }

    return result;
}

float convertToFloatDec(const char* str)
{
    if (!str) return 0.0f;

    int sign = 1;
    if (*str == '-') { sign = -1; ++str; }
    else if (*str == '+') { ++str; }

    double integerPart = 0.0;
    while (std::isdigit(*str)) { integerPart = integerPart * 10 + (*str - '0'); ++str; }

    double fractionPart = 0.0;
    if (*str == '.')
    {
        ++str;
        double div = 10.0;
        while (std::isdigit(*str)) { fractionPart += (*str - '0') / div; div *= 10.0; ++str; }
    }

    double value = integerPart + fractionPart;

    if (*str == 'e' || *str == 'E')
    {
        ++str;
        int expSign = 1;
        if (*str == '-') { expSign = -1; ++str; }
        else if (*str == '+') { ++str; }
        int exponent = 0;
        while (std::isdigit(*str)) { exponent = exponent * 10 + (*str - '0'); ++str; }
        value *= std::pow(10.0, expSign * exponent);
    }

    value = sign * value;
    if (value > std::numeric_limits<float>::max()) throw std::out_of_range("float overflow");
    if (value < -std::numeric_limits<float>::max()) throw std::out_of_range("float underflow");
    return static_cast<float>(value);
}

float convertToFloatHex(const char* str)
{
    if (!str) return 0.0f;

    int sign = 1;
    if (*str == '-') { sign = -1; ++str; }
    else if (*str == '+') { ++str; }

    if (*str == '0' && (str[1] == 'x' || str[1] == 'X')) str += 2;

    unsigned long long integerPart = 0;
    while (std::isxdigit(*str))
    {
        int digit = 0;
        if (std::isdigit(*str)) digit = *str - '0';
        else if (*str >= 'a' && *str <= 'f') digit = *str - 'a' + 10;
        else if (*str >= 'A' && *str <= 'F') digit = *str - 'A' + 10;
        integerPart = integerPart * 16 + digit;
        ++str;
    }

    double fractionPart = 0.0;
    if (*str == '.')
    {
        ++str;
        unsigned long long numerator = 0, denominator = 1;
        while (std::isxdigit(*str))
        {
            int digit = 0;
            if (std::isdigit(*str)) digit = *str - '0';
            else if (*str >= 'a' && *str <= 'f') digit = *str - 'a' + 10;
            else if (*str >= 'A' && *str <= 'F') digit = *str - 'A' + 10;
            numerator = numerator * 16 + digit;
            denominator *= 16;
            ++str;
        }
        fractionPart = static_cast<double>(numerator) / static_cast<double>(denominator);
    }

    double value = static_cast<double>(integerPart) + fractionPart;

    if (*str == 'p' || *str == 'P')
    {
        ++str;
        int expSign = 1;
        if (*str == '-') { expSign = -1; ++str; }
        else if (*str == '+') { ++str; }
        int exponent = 0;
        while (std::isdigit(*str)) { exponent = exponent * 10 + (*str - '0'); ++str; }
        value *= std::pow(2.0, expSign * exponent);
    }

    value = sign * value;
    if (value > std::numeric_limits<float>::max()) throw std::out_of_range("float overflow");
    if (value < -std::numeric_limits<float>::max()) throw std::out_of_range("float underflow");
      return static_cast<float>(value);
    }
