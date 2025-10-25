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

<<EOF>> { RETT(END, loc); }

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

/*
 * 函数：convertToInt
 * 作用：将 C 风格数字字面量字符串解析为整数（long long），
 *       支持十进制、十六进制（0x/0X 前缀）与八进制（以 0 开头）。
 * 参数：
 *   - str: 指向要解析的以 '\0' 结尾的字符串，可带可选的正负号；
 *   - end: 解析终止哨兵字符，当遇到该字符或 '\0' 时停止；常用传入 '\0'；
 *   - isLongLong: 输出标志，若结果超出 int 范围（INT_MIN..INT_MAX），则置 true；
 * 处理：
 *   - 自动识别基数：0x/0X 开头为 16 进制；0 开头且下一位为数字则按 8 进制；否则 10 进制；
 *   - 连续累乘累加构造结果；遇到非本基数合法字符即停止；
 *   - 若前缀为 '-' 则最终结果取相反数；
 * 边界：
 *   - 不进行全面溢出检测（long long 级别），仅通过 isLongLong 提示超出 int 范围；
 * 返回：解析得到的 long long 值（可能超出 int 范围）。
 */
long long convertToInt(const char* str, const char end, bool& isLongLong)
{
    // 该函数用于将字符串转换为整数，能正确处理格式无误的十进制、十六进制和八进制整数
    // 接受一个 isLongLong 引用参数，用于指示结果是否超出 int 范围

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

/*
 * 函数：convertToFloatDec
 * 作用：解析十进制浮点数字面量，支持以下形式：
 *   - [+-]? DIGITS '.' DIGITS? ([eE][+-]?DIGITS)?
 *   - [+-]? '.' DIGITS ([eE][+-]?DIGITS)?
 *   - [+-]? DIGITS [eE][+-]?DIGITS
 * 说明：
 *   - 先解析整数部分与小数部分，再解析科学计数法指数，最终组合为 double；
 *   - 若超出 float 表示范围，抛出 std::out_of_range；
 * 参数：
 *   - str: 指向以 '\0' 结尾的待解析字符串；允许前导正负号；
 * 返回：
 *   - 成功时返回解析后的 float 值；
 *   - 输入为 nullptr 时返回 0.0f。
 */
float convertToFloatDec(const char* str)
{
    // 该函数用于将字符串转换为浮点数，能正确处理格式无误的十进制浮点数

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

/*
 * 函数：convertToFloatHex
 * 作用：解析十六进制浮点数字面量，遵循 C/C++ 语法：
 *   - [+-]? 0x HEX* ('.' HEX*)? [pP][+-]?DIGITS
 * 说明：
 *   - 基数部分按 16 进制解析（整数与小数分开累积），指数部分以 2 为底（p 指数）；
 *   - 先构造 value = integerPart + fractionPart，再乘以 2^(expSign*exponent)；
 *   - 若超出 float 表示范围，抛出 std::out_of_range；
 * 参数：
 *   - str: 指向以 '\0' 结尾的待解析字符串；允许前导正负号与 0x/0X 前缀；
 * 返回：
 *   - 成功时返回解析后的 float 值；
 *   - 输入为 nullptr 时返回 0.0f。
 */
float convertToFloatHex(const char* str)
{
    // 该函数用于将字符串转换为浮点数，能正确处理格式无误的十六进制浮点数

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
