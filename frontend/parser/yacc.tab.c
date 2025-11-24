// A Bison parser, made by GNU Bison 3.8.2.

// Skeleton implementation for Bison LALR(1) parsers in C++

// Copyright (C) 2002-2015, 2018-2021 Free Software Foundation, Inc.

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// As a special exception, you may create a larger work that contains
// part or all of the Bison parser skeleton and distribute that work
// under terms of your choice, so long as that work isn't itself a
// parser generator using the skeleton or a modified version thereof
// as a parser skeleton.  Alternatively, if you modify or redistribute
// the parser skeleton itself, you may (at your option) remove this
// special exception, which will cause the skeleton and the resulting
// Bison output files to be licensed under the GNU General Public
// License without this special exception.

// This special exception was added by the Free Software Foundation in
// version 2.2 of Bison.

// DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
// especially those whose name start with YY_ or yy_.  They are
// private implementation details that can be changed or removed.

// "%code top" blocks.
#line 31 "yacc.y"

    #include <iostream>

    #include <frontend/parser/parser.h>
    #include <frontend/parser/location.hh>
    #include <frontend/parser/scanner.h>
    #include <frontend/parser/yacc.h>

    using namespace FE;
    using namespace FE::AST;

    static YaccParser::symbol_type yylex(Scanner& scanner, Parser &parser)
    {
        (void)parser;
        return scanner.nextToken(); 
    }

    extern size_t errCnt;

#line 59 "yacc.tab.c"




#include "yacc.tab.h"




#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> // FIXME: INFRINGES ON USER NAME SPACE.
#   define YY_(msgid) dgettext ("bison-runtime", msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(msgid) msgid
# endif
#endif


// Whether we are compiled with exception support.
#ifndef YY_EXCEPTIONS
# if defined __GNUC__ && !defined __EXCEPTIONS
#  define YY_EXCEPTIONS 0
# else
#  define YY_EXCEPTIONS 1
# endif
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K].location)
/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

# ifndef YYLLOC_DEFAULT
#  define YYLLOC_DEFAULT(Current, Rhs, N)                               \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).begin  = YYRHSLOC (Rhs, 1).begin;                   \
          (Current).end    = YYRHSLOC (Rhs, N).end;                     \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).begin = (Current).end = YYRHSLOC (Rhs, 0).end;      \
        }                                                               \
    while (false)
# endif


// Enable debugging if requested.
#if YYDEBUG

// A pseudo ostream that takes yydebug_ into account.
# define YYCDEBUG if (yydebug_) (*yycdebug_)

# define YY_SYMBOL_PRINT(Title, Symbol)         \
  do {                                          \
    if (yydebug_)                               \
    {                                           \
      *yycdebug_ << Title << ' ';               \
      yy_print_ (*yycdebug_, Symbol);           \
      *yycdebug_ << '\n';                       \
    }                                           \
  } while (false)

# define YY_REDUCE_PRINT(Rule)          \
  do {                                  \
    if (yydebug_)                       \
      yy_reduce_print_ (Rule);          \
  } while (false)

# define YY_STACK_PRINT()               \
  do {                                  \
    if (yydebug_)                       \
      yy_stack_print_ ();                \
  } while (false)

#else // !YYDEBUG

# define YYCDEBUG if (false) std::cerr
# define YY_SYMBOL_PRINT(Title, Symbol)  YY_USE (Symbol)
# define YY_REDUCE_PRINT(Rule)           static_cast<void> (0)
# define YY_STACK_PRINT()                static_cast<void> (0)

#endif // !YYDEBUG

#define yyerrok         (yyerrstatus_ = 0)
#define yyclearin       (yyla.clear ())

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYRECOVERING()  (!!yyerrstatus_)

#line 4 "yacc.y"
namespace  FE  {
#line 159 "yacc.tab.c"

  /// Build a parser object.
   YaccParser :: YaccParser  (FE::Scanner& scanner_yyarg, FE::Parser& parser_yyarg)
#if YYDEBUG
    : yydebug_ (false),
      yycdebug_ (&std::cerr),
#else
    :
#endif
      scanner (scanner_yyarg),
      parser (parser_yyarg)
  {}

   YaccParser ::~ YaccParser  ()
  {}

   YaccParser ::syntax_error::~syntax_error () YY_NOEXCEPT YY_NOTHROW
  {}

  /*---------.
  | symbol.  |
  `---------*/



  // by_state.
   YaccParser ::by_state::by_state () YY_NOEXCEPT
    : state (empty_state)
  {}

   YaccParser ::by_state::by_state (const by_state& that) YY_NOEXCEPT
    : state (that.state)
  {}

  void
   YaccParser ::by_state::clear () YY_NOEXCEPT
  {
    state = empty_state;
  }

  void
   YaccParser ::by_state::move (by_state& that)
  {
    state = that.state;
    that.clear ();
  }

   YaccParser ::by_state::by_state (state_type s) YY_NOEXCEPT
    : state (s)
  {}

   YaccParser ::symbol_kind_type
   YaccParser ::by_state::kind () const YY_NOEXCEPT
  {
    if (state == empty_state)
      return symbol_kind::S_YYEMPTY;
    else
      return YY_CAST (symbol_kind_type, yystos_[+state]);
  }

   YaccParser ::stack_symbol_type::stack_symbol_type ()
  {}

   YaccParser ::stack_symbol_type::stack_symbol_type (YY_RVREF (stack_symbol_type) that)
    : super_type (YY_MOVE (that.state), YY_MOVE (that.location))
  {
    switch (that.kind ())
    {
      case symbol_kind::S_ASSIGN_EXPR: // ASSIGN_EXPR
      case symbol_kind::S_EXPR: // EXPR
      case symbol_kind::S_NOCOMMA_EXPR: // NOCOMMA_EXPR
      case symbol_kind::S_LOGICAL_OR_EXPR: // LOGICAL_OR_EXPR
      case symbol_kind::S_LOGICAL_AND_EXPR: // LOGICAL_AND_EXPR
      case symbol_kind::S_EQUALITY_EXPR: // EQUALITY_EXPR
      case symbol_kind::S_RELATIONAL_EXPR: // RELATIONAL_EXPR
      case symbol_kind::S_ADDSUB_EXPR: // ADDSUB_EXPR
      case symbol_kind::S_MULDIV_EXPR: // MULDIV_EXPR
      case symbol_kind::S_UNARY_EXPR: // UNARY_EXPR
      case symbol_kind::S_BASIC_EXPR: // BASIC_EXPR
      case symbol_kind::S_FUNC_CALL_EXPR: // FUNC_CALL_EXPR
      case symbol_kind::S_ARRAY_DIMENSION_EXPR: // ARRAY_DIMENSION_EXPR
      case symbol_kind::S_LEFT_VAL_EXPR: // LEFT_VAL_EXPR
      case symbol_kind::S_LITERAL_EXPR: // LITERAL_EXPR
        value.YY_MOVE_OR_COPY< FE::AST::ExprNode* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INITIALIZER: // INITIALIZER
        value.YY_MOVE_OR_COPY< FE::AST::InitDecl* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_UNARY_OP: // UNARY_OP
        value.YY_MOVE_OR_COPY< FE::AST::Operator > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PARAM_DECLARATOR: // PARAM_DECLARATOR
        value.YY_MOVE_OR_COPY< FE::AST::ParamDeclarator* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PROGRAM: // PROGRAM
        value.YY_MOVE_OR_COPY< FE::AST::Root* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STMT: // STMT
      case symbol_kind::S_CONTINUE_STMT: // CONTINUE_STMT
      case symbol_kind::S_EXPR_STMT: // EXPR_STMT
      case symbol_kind::S_VAR_DECL_STMT: // VAR_DECL_STMT
      case symbol_kind::S_BLOCK_STMT: // BLOCK_STMT
      case symbol_kind::S_FUNC_BODY: // FUNC_BODY
      case symbol_kind::S_FUNC_DECL_STMT: // FUNC_DECL_STMT
      case symbol_kind::S_FOR_STMT: // FOR_STMT
      case symbol_kind::S_IF_STMT: // IF_STMT
      case symbol_kind::S_WHILE_STMT: // WHILE_STMT
      case symbol_kind::S_RETURN_STMT: // RETURN_STMT
      case symbol_kind::S_BREAK_STMT: // BREAK_STMT
        value.YY_MOVE_OR_COPY< FE::AST::StmtNode* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_TYPE: // TYPE
        value.YY_MOVE_OR_COPY< FE::AST::Type* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATION: // VAR_DECLARATION
        value.YY_MOVE_OR_COPY< FE::AST::VarDeclaration* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATOR: // VAR_DECLARATOR
        value.YY_MOVE_OR_COPY< FE::AST::VarDeclarator* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_FLOAT_CONST: // FLOAT_CONST
        value.YY_MOVE_OR_COPY< float > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INT_CONST: // INT_CONST
        value.YY_MOVE_OR_COPY< int > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_LL_CONST: // LL_CONST
        value.YY_MOVE_OR_COPY< long long > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STR_CONST: // STR_CONST
      case symbol_kind::S_ERR_TOKEN: // ERR_TOKEN
      case symbol_kind::S_SLASH_COMMENT: // SLASH_COMMENT
      case symbol_kind::S_IDENT: // IDENT
        value.YY_MOVE_OR_COPY< std::string > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_EXPR_LIST: // EXPR_LIST
      case symbol_kind::S_ARRAY_DIMENSION_EXPR_LIST: // ARRAY_DIMENSION_EXPR_LIST
        value.YY_MOVE_OR_COPY< std::vector<FE::AST::ExprNode*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INITIALIZER_LIST: // INITIALIZER_LIST
        value.YY_MOVE_OR_COPY< std::vector<FE::AST::InitDecl*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PARAM_DECLARATOR_LIST: // PARAM_DECLARATOR_LIST
        value.YY_MOVE_OR_COPY< std::vector<FE::AST::ParamDeclarator*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STMT_LIST: // STMT_LIST
        value.YY_MOVE_OR_COPY< std::vector<FE::AST::StmtNode*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATOR_LIST: // VAR_DECLARATOR_LIST
        value.YY_MOVE_OR_COPY< std::vector<FE::AST::VarDeclarator*>* > (YY_MOVE (that.value));
        break;

      default:
        break;
    }

#if 201103L <= YY_CPLUSPLUS
    // that is emptied.
    that.state = empty_state;
#endif
  }

   YaccParser ::stack_symbol_type::stack_symbol_type (state_type s, YY_MOVE_REF (symbol_type) that)
    : super_type (s, YY_MOVE (that.location))
  {
    switch (that.kind ())
    {
      case symbol_kind::S_ASSIGN_EXPR: // ASSIGN_EXPR
      case symbol_kind::S_EXPR: // EXPR
      case symbol_kind::S_NOCOMMA_EXPR: // NOCOMMA_EXPR
      case symbol_kind::S_LOGICAL_OR_EXPR: // LOGICAL_OR_EXPR
      case symbol_kind::S_LOGICAL_AND_EXPR: // LOGICAL_AND_EXPR
      case symbol_kind::S_EQUALITY_EXPR: // EQUALITY_EXPR
      case symbol_kind::S_RELATIONAL_EXPR: // RELATIONAL_EXPR
      case symbol_kind::S_ADDSUB_EXPR: // ADDSUB_EXPR
      case symbol_kind::S_MULDIV_EXPR: // MULDIV_EXPR
      case symbol_kind::S_UNARY_EXPR: // UNARY_EXPR
      case symbol_kind::S_BASIC_EXPR: // BASIC_EXPR
      case symbol_kind::S_FUNC_CALL_EXPR: // FUNC_CALL_EXPR
      case symbol_kind::S_ARRAY_DIMENSION_EXPR: // ARRAY_DIMENSION_EXPR
      case symbol_kind::S_LEFT_VAL_EXPR: // LEFT_VAL_EXPR
      case symbol_kind::S_LITERAL_EXPR: // LITERAL_EXPR
        value.move< FE::AST::ExprNode* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INITIALIZER: // INITIALIZER
        value.move< FE::AST::InitDecl* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_UNARY_OP: // UNARY_OP
        value.move< FE::AST::Operator > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PARAM_DECLARATOR: // PARAM_DECLARATOR
        value.move< FE::AST::ParamDeclarator* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PROGRAM: // PROGRAM
        value.move< FE::AST::Root* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STMT: // STMT
      case symbol_kind::S_CONTINUE_STMT: // CONTINUE_STMT
      case symbol_kind::S_EXPR_STMT: // EXPR_STMT
      case symbol_kind::S_VAR_DECL_STMT: // VAR_DECL_STMT
      case symbol_kind::S_BLOCK_STMT: // BLOCK_STMT
      case symbol_kind::S_FUNC_BODY: // FUNC_BODY
      case symbol_kind::S_FUNC_DECL_STMT: // FUNC_DECL_STMT
      case symbol_kind::S_FOR_STMT: // FOR_STMT
      case symbol_kind::S_IF_STMT: // IF_STMT
      case symbol_kind::S_WHILE_STMT: // WHILE_STMT
      case symbol_kind::S_RETURN_STMT: // RETURN_STMT
      case symbol_kind::S_BREAK_STMT: // BREAK_STMT
        value.move< FE::AST::StmtNode* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_TYPE: // TYPE
        value.move< FE::AST::Type* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATION: // VAR_DECLARATION
        value.move< FE::AST::VarDeclaration* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATOR: // VAR_DECLARATOR
        value.move< FE::AST::VarDeclarator* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_FLOAT_CONST: // FLOAT_CONST
        value.move< float > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INT_CONST: // INT_CONST
        value.move< int > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_LL_CONST: // LL_CONST
        value.move< long long > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STR_CONST: // STR_CONST
      case symbol_kind::S_ERR_TOKEN: // ERR_TOKEN
      case symbol_kind::S_SLASH_COMMENT: // SLASH_COMMENT
      case symbol_kind::S_IDENT: // IDENT
        value.move< std::string > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_EXPR_LIST: // EXPR_LIST
      case symbol_kind::S_ARRAY_DIMENSION_EXPR_LIST: // ARRAY_DIMENSION_EXPR_LIST
        value.move< std::vector<FE::AST::ExprNode*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INITIALIZER_LIST: // INITIALIZER_LIST
        value.move< std::vector<FE::AST::InitDecl*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_PARAM_DECLARATOR_LIST: // PARAM_DECLARATOR_LIST
        value.move< std::vector<FE::AST::ParamDeclarator*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STMT_LIST: // STMT_LIST
        value.move< std::vector<FE::AST::StmtNode*>* > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_VAR_DECLARATOR_LIST: // VAR_DECLARATOR_LIST
        value.move< std::vector<FE::AST::VarDeclarator*>* > (YY_MOVE (that.value));
        break;

      default:
        break;
    }

    // that is emptied.
    that.kind_ = symbol_kind::S_YYEMPTY;
  }

#if YY_CPLUSPLUS < 201103L
   YaccParser ::stack_symbol_type&
   YaccParser ::stack_symbol_type::operator= (const stack_symbol_type& that)
  {
    state = that.state;
    switch (that.kind ())
    {
      case symbol_kind::S_ASSIGN_EXPR: // ASSIGN_EXPR
      case symbol_kind::S_EXPR: // EXPR
      case symbol_kind::S_NOCOMMA_EXPR: // NOCOMMA_EXPR
      case symbol_kind::S_LOGICAL_OR_EXPR: // LOGICAL_OR_EXPR
      case symbol_kind::S_LOGICAL_AND_EXPR: // LOGICAL_AND_EXPR
      case symbol_kind::S_EQUALITY_EXPR: // EQUALITY_EXPR
      case symbol_kind::S_RELATIONAL_EXPR: // RELATIONAL_EXPR
      case symbol_kind::S_ADDSUB_EXPR: // ADDSUB_EXPR
      case symbol_kind::S_MULDIV_EXPR: // MULDIV_EXPR
      case symbol_kind::S_UNARY_EXPR: // UNARY_EXPR
      case symbol_kind::S_BASIC_EXPR: // BASIC_EXPR
      case symbol_kind::S_FUNC_CALL_EXPR: // FUNC_CALL_EXPR
      case symbol_kind::S_ARRAY_DIMENSION_EXPR: // ARRAY_DIMENSION_EXPR
      case symbol_kind::S_LEFT_VAL_EXPR: // LEFT_VAL_EXPR
      case symbol_kind::S_LITERAL_EXPR: // LITERAL_EXPR
        value.copy< FE::AST::ExprNode* > (that.value);
        break;

      case symbol_kind::S_INITIALIZER: // INITIALIZER
        value.copy< FE::AST::InitDecl* > (that.value);
        break;

      case symbol_kind::S_UNARY_OP: // UNARY_OP
        value.copy< FE::AST::Operator > (that.value);
        break;

      case symbol_kind::S_PARAM_DECLARATOR: // PARAM_DECLARATOR
        value.copy< FE::AST::ParamDeclarator* > (that.value);
        break;

      case symbol_kind::S_PROGRAM: // PROGRAM
        value.copy< FE::AST::Root* > (that.value);
        break;

      case symbol_kind::S_STMT: // STMT
      case symbol_kind::S_CONTINUE_STMT: // CONTINUE_STMT
      case symbol_kind::S_EXPR_STMT: // EXPR_STMT
      case symbol_kind::S_VAR_DECL_STMT: // VAR_DECL_STMT
      case symbol_kind::S_BLOCK_STMT: // BLOCK_STMT
      case symbol_kind::S_FUNC_BODY: // FUNC_BODY
      case symbol_kind::S_FUNC_DECL_STMT: // FUNC_DECL_STMT
      case symbol_kind::S_FOR_STMT: // FOR_STMT
      case symbol_kind::S_IF_STMT: // IF_STMT
      case symbol_kind::S_WHILE_STMT: // WHILE_STMT
      case symbol_kind::S_RETURN_STMT: // RETURN_STMT
      case symbol_kind::S_BREAK_STMT: // BREAK_STMT
        value.copy< FE::AST::StmtNode* > (that.value);
        break;

      case symbol_kind::S_TYPE: // TYPE
        value.copy< FE::AST::Type* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATION: // VAR_DECLARATION
        value.copy< FE::AST::VarDeclaration* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATOR: // VAR_DECLARATOR
        value.copy< FE::AST::VarDeclarator* > (that.value);
        break;

      case symbol_kind::S_FLOAT_CONST: // FLOAT_CONST
        value.copy< float > (that.value);
        break;

      case symbol_kind::S_INT_CONST: // INT_CONST
        value.copy< int > (that.value);
        break;

      case symbol_kind::S_LL_CONST: // LL_CONST
        value.copy< long long > (that.value);
        break;

      case symbol_kind::S_STR_CONST: // STR_CONST
      case symbol_kind::S_ERR_TOKEN: // ERR_TOKEN
      case symbol_kind::S_SLASH_COMMENT: // SLASH_COMMENT
      case symbol_kind::S_IDENT: // IDENT
        value.copy< std::string > (that.value);
        break;

      case symbol_kind::S_EXPR_LIST: // EXPR_LIST
      case symbol_kind::S_ARRAY_DIMENSION_EXPR_LIST: // ARRAY_DIMENSION_EXPR_LIST
        value.copy< std::vector<FE::AST::ExprNode*>* > (that.value);
        break;

      case symbol_kind::S_INITIALIZER_LIST: // INITIALIZER_LIST
        value.copy< std::vector<FE::AST::InitDecl*>* > (that.value);
        break;

      case symbol_kind::S_PARAM_DECLARATOR_LIST: // PARAM_DECLARATOR_LIST
        value.copy< std::vector<FE::AST::ParamDeclarator*>* > (that.value);
        break;

      case symbol_kind::S_STMT_LIST: // STMT_LIST
        value.copy< std::vector<FE::AST::StmtNode*>* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATOR_LIST: // VAR_DECLARATOR_LIST
        value.copy< std::vector<FE::AST::VarDeclarator*>* > (that.value);
        break;

      default:
        break;
    }

    location = that.location;
    return *this;
  }

   YaccParser ::stack_symbol_type&
   YaccParser ::stack_symbol_type::operator= (stack_symbol_type& that)
  {
    state = that.state;
    switch (that.kind ())
    {
      case symbol_kind::S_ASSIGN_EXPR: // ASSIGN_EXPR
      case symbol_kind::S_EXPR: // EXPR
      case symbol_kind::S_NOCOMMA_EXPR: // NOCOMMA_EXPR
      case symbol_kind::S_LOGICAL_OR_EXPR: // LOGICAL_OR_EXPR
      case symbol_kind::S_LOGICAL_AND_EXPR: // LOGICAL_AND_EXPR
      case symbol_kind::S_EQUALITY_EXPR: // EQUALITY_EXPR
      case symbol_kind::S_RELATIONAL_EXPR: // RELATIONAL_EXPR
      case symbol_kind::S_ADDSUB_EXPR: // ADDSUB_EXPR
      case symbol_kind::S_MULDIV_EXPR: // MULDIV_EXPR
      case symbol_kind::S_UNARY_EXPR: // UNARY_EXPR
      case symbol_kind::S_BASIC_EXPR: // BASIC_EXPR
      case symbol_kind::S_FUNC_CALL_EXPR: // FUNC_CALL_EXPR
      case symbol_kind::S_ARRAY_DIMENSION_EXPR: // ARRAY_DIMENSION_EXPR
      case symbol_kind::S_LEFT_VAL_EXPR: // LEFT_VAL_EXPR
      case symbol_kind::S_LITERAL_EXPR: // LITERAL_EXPR
        value.move< FE::AST::ExprNode* > (that.value);
        break;

      case symbol_kind::S_INITIALIZER: // INITIALIZER
        value.move< FE::AST::InitDecl* > (that.value);
        break;

      case symbol_kind::S_UNARY_OP: // UNARY_OP
        value.move< FE::AST::Operator > (that.value);
        break;

      case symbol_kind::S_PARAM_DECLARATOR: // PARAM_DECLARATOR
        value.move< FE::AST::ParamDeclarator* > (that.value);
        break;

      case symbol_kind::S_PROGRAM: // PROGRAM
        value.move< FE::AST::Root* > (that.value);
        break;

      case symbol_kind::S_STMT: // STMT
      case symbol_kind::S_CONTINUE_STMT: // CONTINUE_STMT
      case symbol_kind::S_EXPR_STMT: // EXPR_STMT
      case symbol_kind::S_VAR_DECL_STMT: // VAR_DECL_STMT
      case symbol_kind::S_BLOCK_STMT: // BLOCK_STMT
      case symbol_kind::S_FUNC_BODY: // FUNC_BODY
      case symbol_kind::S_FUNC_DECL_STMT: // FUNC_DECL_STMT
      case symbol_kind::S_FOR_STMT: // FOR_STMT
      case symbol_kind::S_IF_STMT: // IF_STMT
      case symbol_kind::S_WHILE_STMT: // WHILE_STMT
      case symbol_kind::S_RETURN_STMT: // RETURN_STMT
      case symbol_kind::S_BREAK_STMT: // BREAK_STMT
        value.move< FE::AST::StmtNode* > (that.value);
        break;

      case symbol_kind::S_TYPE: // TYPE
        value.move< FE::AST::Type* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATION: // VAR_DECLARATION
        value.move< FE::AST::VarDeclaration* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATOR: // VAR_DECLARATOR
        value.move< FE::AST::VarDeclarator* > (that.value);
        break;

      case symbol_kind::S_FLOAT_CONST: // FLOAT_CONST
        value.move< float > (that.value);
        break;

      case symbol_kind::S_INT_CONST: // INT_CONST
        value.move< int > (that.value);
        break;

      case symbol_kind::S_LL_CONST: // LL_CONST
        value.move< long long > (that.value);
        break;

      case symbol_kind::S_STR_CONST: // STR_CONST
      case symbol_kind::S_ERR_TOKEN: // ERR_TOKEN
      case symbol_kind::S_SLASH_COMMENT: // SLASH_COMMENT
      case symbol_kind::S_IDENT: // IDENT
        value.move< std::string > (that.value);
        break;

      case symbol_kind::S_EXPR_LIST: // EXPR_LIST
      case symbol_kind::S_ARRAY_DIMENSION_EXPR_LIST: // ARRAY_DIMENSION_EXPR_LIST
        value.move< std::vector<FE::AST::ExprNode*>* > (that.value);
        break;

      case symbol_kind::S_INITIALIZER_LIST: // INITIALIZER_LIST
        value.move< std::vector<FE::AST::InitDecl*>* > (that.value);
        break;

      case symbol_kind::S_PARAM_DECLARATOR_LIST: // PARAM_DECLARATOR_LIST
        value.move< std::vector<FE::AST::ParamDeclarator*>* > (that.value);
        break;

      case symbol_kind::S_STMT_LIST: // STMT_LIST
        value.move< std::vector<FE::AST::StmtNode*>* > (that.value);
        break;

      case symbol_kind::S_VAR_DECLARATOR_LIST: // VAR_DECLARATOR_LIST
        value.move< std::vector<FE::AST::VarDeclarator*>* > (that.value);
        break;

      default:
        break;
    }

    location = that.location;
    // that is emptied.
    that.state = empty_state;
    return *this;
  }
#endif

  template <typename Base>
  void
   YaccParser ::yy_destroy_ (const char* yymsg, basic_symbol<Base>& yysym) const
  {
    if (yymsg)
      YY_SYMBOL_PRINT (yymsg, yysym);
  }

#if YYDEBUG
  template <typename Base>
  void
   YaccParser ::yy_print_ (std::ostream& yyo, const basic_symbol<Base>& yysym) const
  {
    std::ostream& yyoutput = yyo;
    YY_USE (yyoutput);
    if (yysym.empty ())
      yyo << "empty symbol";
    else
      {
        symbol_kind_type yykind = yysym.kind ();
        yyo << (yykind < YYNTOKENS ? "token" : "nterm")
            << ' ' << yysym.name () << " ("
            << yysym.location << ": ";
        YY_USE (yykind);
        yyo << ')';
      }
  }
#endif

  void
   YaccParser ::yypush_ (const char* m, YY_MOVE_REF (stack_symbol_type) sym)
  {
    if (m)
      YY_SYMBOL_PRINT (m, sym);
    yystack_.push (YY_MOVE (sym));
  }

  void
   YaccParser ::yypush_ (const char* m, state_type s, YY_MOVE_REF (symbol_type) sym)
  {
#if 201103L <= YY_CPLUSPLUS
    yypush_ (m, stack_symbol_type (s, std::move (sym)));
#else
    stack_symbol_type ss (s, sym);
    yypush_ (m, ss);
#endif
  }

  void
   YaccParser ::yypop_ (int n) YY_NOEXCEPT
  {
    yystack_.pop (n);
  }

#if YYDEBUG
  std::ostream&
   YaccParser ::debug_stream () const
  {
    return *yycdebug_;
  }

  void
   YaccParser ::set_debug_stream (std::ostream& o)
  {
    yycdebug_ = &o;
  }


   YaccParser ::debug_level_type
   YaccParser ::debug_level () const
  {
    return yydebug_;
  }

  void
   YaccParser ::set_debug_level (debug_level_type l)
  {
    yydebug_ = l;
  }
#endif // YYDEBUG

   YaccParser ::state_type
   YaccParser ::yy_lr_goto_state_ (state_type yystate, int yysym)
  {
    int yyr = yypgoto_[yysym - YYNTOKENS] + yystate;
    if (0 <= yyr && yyr <= yylast_ && yycheck_[yyr] == yystate)
      return yytable_[yyr];
    else
      return yydefgoto_[yysym - YYNTOKENS];
  }

  bool
   YaccParser ::yy_pact_value_is_default_ (int yyvalue) YY_NOEXCEPT
  {
    return yyvalue == yypact_ninf_;
  }

  bool
   YaccParser ::yy_table_value_is_error_ (int yyvalue) YY_NOEXCEPT
  {
    return yyvalue == yytable_ninf_;
  }

  int
   YaccParser ::operator() ()
  {
    return parse ();
  }

  int
   YaccParser ::parse ()
  {
    int yyn;
    /// Length of the RHS of the rule being reduced.
    int yylen = 0;

    // Error handling.
    int yynerrs_ = 0;
    int yyerrstatus_ = 0;

    /// The lookahead symbol.
    symbol_type yyla;

    /// The locations where the error started and ended.
    stack_symbol_type yyerror_range[3];

    /// The return value of parse ().
    int yyresult;

#if YY_EXCEPTIONS
    try
#endif // YY_EXCEPTIONS
      {
    YYCDEBUG << "Starting parse\n";


    /* Initialize the stack.  The initial state will be set in
       yynewstate, since the latter expects the semantical and the
       location values to have been already stored, initialize these
       stacks with a primary value.  */
    yystack_.clear ();
    yypush_ (YY_NULLPTR, 0, YY_MOVE (yyla));

  /*-----------------------------------------------.
  | yynewstate -- push a new symbol on the stack.  |
  `-----------------------------------------------*/
  yynewstate:
    YYCDEBUG << "Entering state " << int (yystack_[0].state) << '\n';
    YY_STACK_PRINT ();

    // Accept?
    if (yystack_[0].state == yyfinal_)
      YYACCEPT;

    goto yybackup;


  /*-----------.
  | yybackup.  |
  `-----------*/
  yybackup:
    // Try to take a decision without lookahead.
    yyn = yypact_[+yystack_[0].state];
    if (yy_pact_value_is_default_ (yyn))
      goto yydefault;

    // Read a lookahead token.
    if (yyla.empty ())
      {
        YYCDEBUG << "Reading a token\n";
#if YY_EXCEPTIONS
        try
#endif // YY_EXCEPTIONS
          {
            symbol_type yylookahead (yylex (scanner, parser));
            yyla.move (yylookahead);
          }
#if YY_EXCEPTIONS
        catch (const syntax_error& yyexc)
          {
            YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
            error (yyexc);
            goto yyerrlab1;
          }
#endif // YY_EXCEPTIONS
      }
    YY_SYMBOL_PRINT ("Next token is", yyla);

    if (yyla.kind () == symbol_kind::S_YYerror)
    {
      // The scanner already issued an error message, process directly
      // to error recovery.  But do not keep the error token as
      // lookahead, it is too special and may lead us to an endless
      // loop in error recovery. */
      yyla.kind_ = symbol_kind::S_YYUNDEF;
      goto yyerrlab1;
    }

    /* If the proper action on seeing token YYLA.TYPE is to reduce or
       to detect an error, take that action.  */
    yyn += yyla.kind ();
    if (yyn < 0 || yylast_ < yyn || yycheck_[yyn] != yyla.kind ())
      {
        goto yydefault;
      }

    // Reduce or error.
    yyn = yytable_[yyn];
    if (yyn <= 0)
      {
        if (yy_table_value_is_error_ (yyn))
          goto yyerrlab;
        yyn = -yyn;
        goto yyreduce;
      }

    // Count tokens shifted since error; after three, turn off error status.
    if (yyerrstatus_)
      --yyerrstatus_;

    // Shift the lookahead token.
    yypush_ ("Shifting", state_type (yyn), YY_MOVE (yyla));
    goto yynewstate;


  /*-----------------------------------------------------------.
  | yydefault -- do the default action for the current state.  |
  `-----------------------------------------------------------*/
  yydefault:
    yyn = yydefact_[+yystack_[0].state];
    if (yyn == 0)
      goto yyerrlab;
    goto yyreduce;


  /*-----------------------------.
  | yyreduce -- do a reduction.  |
  `-----------------------------*/
  yyreduce:
    yylen = yyr2_[yyn];
    {
      stack_symbol_type yylhs;
      yylhs.state = yy_lr_goto_state_ (yystack_[yylen].state, yyr1_[yyn]);
      /* Variants are always initialized to an empty instance of the
         correct type. The default '$$ = $1' action is NOT applied
         when using variants.  */
      switch (yyr1_[yyn])
    {
      case symbol_kind::S_ASSIGN_EXPR: // ASSIGN_EXPR
      case symbol_kind::S_EXPR: // EXPR
      case symbol_kind::S_NOCOMMA_EXPR: // NOCOMMA_EXPR
      case symbol_kind::S_LOGICAL_OR_EXPR: // LOGICAL_OR_EXPR
      case symbol_kind::S_LOGICAL_AND_EXPR: // LOGICAL_AND_EXPR
      case symbol_kind::S_EQUALITY_EXPR: // EQUALITY_EXPR
      case symbol_kind::S_RELATIONAL_EXPR: // RELATIONAL_EXPR
      case symbol_kind::S_ADDSUB_EXPR: // ADDSUB_EXPR
      case symbol_kind::S_MULDIV_EXPR: // MULDIV_EXPR
      case symbol_kind::S_UNARY_EXPR: // UNARY_EXPR
      case symbol_kind::S_BASIC_EXPR: // BASIC_EXPR
      case symbol_kind::S_FUNC_CALL_EXPR: // FUNC_CALL_EXPR
      case symbol_kind::S_ARRAY_DIMENSION_EXPR: // ARRAY_DIMENSION_EXPR
      case symbol_kind::S_LEFT_VAL_EXPR: // LEFT_VAL_EXPR
      case symbol_kind::S_LITERAL_EXPR: // LITERAL_EXPR
        yylhs.value.emplace< FE::AST::ExprNode* > ();
        break;

      case symbol_kind::S_INITIALIZER: // INITIALIZER
        yylhs.value.emplace< FE::AST::InitDecl* > ();
        break;

      case symbol_kind::S_UNARY_OP: // UNARY_OP
        yylhs.value.emplace< FE::AST::Operator > ();
        break;

      case symbol_kind::S_PARAM_DECLARATOR: // PARAM_DECLARATOR
        yylhs.value.emplace< FE::AST::ParamDeclarator* > ();
        break;

      case symbol_kind::S_PROGRAM: // PROGRAM
        yylhs.value.emplace< FE::AST::Root* > ();
        break;

      case symbol_kind::S_STMT: // STMT
      case symbol_kind::S_CONTINUE_STMT: // CONTINUE_STMT
      case symbol_kind::S_EXPR_STMT: // EXPR_STMT
      case symbol_kind::S_VAR_DECL_STMT: // VAR_DECL_STMT
      case symbol_kind::S_BLOCK_STMT: // BLOCK_STMT
      case symbol_kind::S_FUNC_BODY: // FUNC_BODY
      case symbol_kind::S_FUNC_DECL_STMT: // FUNC_DECL_STMT
      case symbol_kind::S_FOR_STMT: // FOR_STMT
      case symbol_kind::S_IF_STMT: // IF_STMT
      case symbol_kind::S_WHILE_STMT: // WHILE_STMT
      case symbol_kind::S_RETURN_STMT: // RETURN_STMT
      case symbol_kind::S_BREAK_STMT: // BREAK_STMT
        yylhs.value.emplace< FE::AST::StmtNode* > ();
        break;

      case symbol_kind::S_TYPE: // TYPE
        yylhs.value.emplace< FE::AST::Type* > ();
        break;

      case symbol_kind::S_VAR_DECLARATION: // VAR_DECLARATION
        yylhs.value.emplace< FE::AST::VarDeclaration* > ();
        break;

      case symbol_kind::S_VAR_DECLARATOR: // VAR_DECLARATOR
        yylhs.value.emplace< FE::AST::VarDeclarator* > ();
        break;

      case symbol_kind::S_FLOAT_CONST: // FLOAT_CONST
        yylhs.value.emplace< float > ();
        break;

      case symbol_kind::S_INT_CONST: // INT_CONST
        yylhs.value.emplace< int > ();
        break;

      case symbol_kind::S_LL_CONST: // LL_CONST
        yylhs.value.emplace< long long > ();
        break;

      case symbol_kind::S_STR_CONST: // STR_CONST
      case symbol_kind::S_ERR_TOKEN: // ERR_TOKEN
      case symbol_kind::S_SLASH_COMMENT: // SLASH_COMMENT
      case symbol_kind::S_IDENT: // IDENT
        yylhs.value.emplace< std::string > ();
        break;

      case symbol_kind::S_EXPR_LIST: // EXPR_LIST
      case symbol_kind::S_ARRAY_DIMENSION_EXPR_LIST: // ARRAY_DIMENSION_EXPR_LIST
        yylhs.value.emplace< std::vector<FE::AST::ExprNode*>* > ();
        break;

      case symbol_kind::S_INITIALIZER_LIST: // INITIALIZER_LIST
        yylhs.value.emplace< std::vector<FE::AST::InitDecl*>* > ();
        break;

      case symbol_kind::S_PARAM_DECLARATOR_LIST: // PARAM_DECLARATOR_LIST
        yylhs.value.emplace< std::vector<FE::AST::ParamDeclarator*>* > ();
        break;

      case symbol_kind::S_STMT_LIST: // STMT_LIST
        yylhs.value.emplace< std::vector<FE::AST::StmtNode*>* > ();
        break;

      case symbol_kind::S_VAR_DECLARATOR_LIST: // VAR_DECLARATOR_LIST
        yylhs.value.emplace< std::vector<FE::AST::VarDeclarator*>* > ();
        break;

      default:
        break;
    }


      // Default location.
      {
        stack_type::slice range (yystack_, yylen);
        YYLLOC_DEFAULT (yylhs.location, range, yylen);
        yyerror_range[1].location = yylhs.location;
      }

      // Perform the reduction.
      YY_REDUCE_PRINT (yyn);
#if YY_EXCEPTIONS
      try
#endif // YY_EXCEPTIONS
        {
          switch (yyn)
            {
<<<<<<< HEAD
  case 2: // PROGRAM: STMT_LIST END
#line 140 "yacc.y"
                  {
        yylhs.value.as < FE::AST::Root* > () = new Root(yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > ());
=======
  case 2: // PROGRAM: STMT_LIST
#line 140 "yacc.y"
              {
        yylhs.value.as < FE::AST::Root* > () = new Root(yystack_[0].value.as < std::vector<FE::AST::StmtNode*>* > ());
>>>>>>> yacc二义性
        parser.ast = yylhs.value.as < FE::AST::Root* > ();
    }
#line 1062 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 3: // STMT_LIST: STMT
#line 147 "yacc.y"
=======
  case 3: // PROGRAM: PROGRAM END
#line 144 "yacc.y"
                  {
        YYACCEPT;
    }
#line 1070 "yacc.tab.c"
    break;

  case 4: // STMT_LIST: STMT
#line 150 "yacc.y"
>>>>>>> yacc二义性
         {
        yylhs.value.as < std::vector<FE::AST::StmtNode*>* > () = new std::vector<StmtNode*>();
        if (yystack_[0].value.as < FE::AST::StmtNode* > ()) yylhs.value.as < std::vector<FE::AST::StmtNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::StmtNode* > ());
    }
<<<<<<< HEAD
#line 1071 "yacc.tab.c"
    break;

  case 4: // STMT_LIST: STMT_LIST STMT
#line 151 "yacc.y"
=======
#line 1079 "yacc.tab.c"
    break;

  case 5: // STMT_LIST: STMT_LIST STMT
#line 154 "yacc.y"
>>>>>>> yacc二义性
                     {
        yylhs.value.as < std::vector<FE::AST::StmtNode*>* > () = yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > ();
        if (yystack_[0].value.as < FE::AST::StmtNode* > ()) yylhs.value.as < std::vector<FE::AST::StmtNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::StmtNode* > ());
    }
<<<<<<< HEAD
#line 1080 "yacc.tab.c"
    break;

  case 5: // STMT: EXPR_STMT
#line 158 "yacc.y"
              {
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1088 "yacc.tab.c"
    break;

  case 6: // STMT: VAR_DECL_STMT
#line 161 "yacc.y"
                    {
=======
#line 1088 "yacc.tab.c"
    break;

  case 6: // STMT: EXPR_STMT
#line 161 "yacc.y"
              {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1096 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 7: // STMT: FUNC_DECL_STMT
#line 164 "yacc.y"
                     {
=======
  case 7: // STMT: VAR_DECL_STMT
#line 164 "yacc.y"
                    {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1104 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 8: // STMT: BLOCK_STMT
#line 167 "yacc.y"
                 {
=======
  case 8: // STMT: FUNC_DECL_STMT
#line 167 "yacc.y"
                     {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1112 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 9: // STMT: FOR_STMT
#line 170 "yacc.y"
               {
=======
  case 9: // STMT: BLOCK_STMT
#line 170 "yacc.y"
                 {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1120 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 10: // STMT: IF_STMT
#line 173 "yacc.y"
              {
=======
  case 10: // STMT: FOR_STMT
#line 173 "yacc.y"
               {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1128 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 11: // STMT: WHILE_STMT
#line 176 "yacc.y"
                 {
=======
  case 11: // STMT: IF_STMT
#line 176 "yacc.y"
              {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1136 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 12: // STMT: RETURN_STMT
#line 179 "yacc.y"
                  {
=======
  case 12: // STMT: WHILE_STMT
#line 179 "yacc.y"
                 {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1144 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 13: // STMT: BREAK_STMT
#line 182 "yacc.y"
                 {
=======
  case 13: // STMT: RETURN_STMT
#line 182 "yacc.y"
                  {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1152 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 14: // STMT: CONTINUE_STMT
#line 185 "yacc.y"
                    {
=======
  case 14: // STMT: BREAK_STMT
#line 185 "yacc.y"
                 {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
    }
#line 1160 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 15: // STMT: SEMICOLON
#line 188 "yacc.y"
                {
        yylhs.value.as < FE::AST::StmtNode* > () = nullptr;
=======
  case 15: // STMT: CONTINUE_STMT
#line 188 "yacc.y"
                    {
        yylhs.value.as < FE::AST::StmtNode* > () = yystack_[0].value.as < FE::AST::StmtNode* > ();
>>>>>>> yacc二义性
    }
#line 1168 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 16: // STMT: SLASH_COMMENT
#line 191 "yacc.y"
                    {
=======
  case 16: // STMT: SEMICOLON
#line 191 "yacc.y"
                {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::StmtNode* > () = nullptr;
    }
#line 1176 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 17: // CONTINUE_STMT: CONTINUE SEMICOLON
#line 198 "yacc.y"
                       {
        yylhs.value.as < FE::AST::StmtNode* > () = new ContinueStmt(yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 17: // STMT: SLASH_COMMENT
#line 194 "yacc.y"
                    {
        yylhs.value.as < FE::AST::StmtNode* > () = nullptr;
>>>>>>> yacc二义性
    }
#line 1184 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 18: // EXPR_STMT: EXPR SEMICOLON
#line 204 "yacc.y"
                   {
        yylhs.value.as < FE::AST::StmtNode* > () = new ExprStmt(yystack_[1].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 18: // CONTINUE_STMT: CONTINUE SEMICOLON
#line 201 "yacc.y"
                       {
        yylhs.value.as < FE::AST::StmtNode* > () = new ContinueStmt(yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1192 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 19: // VAR_DECLARATION: TYPE VAR_DECLARATOR_LIST
#line 210 "yacc.y"
                             {
        yylhs.value.as < FE::AST::VarDeclaration* > () = new VarDeclaration(yystack_[1].value.as < FE::AST::Type* > (), yystack_[0].value.as < std::vector<FE::AST::VarDeclarator*>* > (), false, yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 19: // EXPR_STMT: EXPR SEMICOLON
#line 207 "yacc.y"
                   {
        yylhs.value.as < FE::AST::StmtNode* > () = new ExprStmt(yystack_[1].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1200 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 20: // VAR_DECLARATION: CONST TYPE VAR_DECLARATOR_LIST
#line 213 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::VarDeclaration* > () = new VarDeclaration(yystack_[1].value.as < FE::AST::Type* > (), yystack_[0].value.as < std::vector<FE::AST::VarDeclarator*>* > (), true, yystack_[2].location.begin.line, yystack_[2].location.begin.column);
=======
  case 20: // VAR_DECLARATION: TYPE VAR_DECLARATOR_LIST
#line 213 "yacc.y"
                             {
        yylhs.value.as < FE::AST::VarDeclaration* > () = new VarDeclaration(yystack_[1].value.as < FE::AST::Type* > (), yystack_[0].value.as < std::vector<FE::AST::VarDeclarator*>* > (), false, yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1208 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 21: // VAR_DECL_STMT: VAR_DECLARATION SEMICOLON
#line 219 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new VarDeclStmt(yystack_[1].value.as < FE::AST::VarDeclaration* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 21: // VAR_DECLARATION: CONST TYPE VAR_DECLARATOR_LIST
#line 216 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::VarDeclaration* > () = new VarDeclaration(yystack_[1].value.as < FE::AST::Type* > (), yystack_[0].value.as < std::vector<FE::AST::VarDeclarator*>* > (), true, yystack_[2].location.begin.line, yystack_[2].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1216 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 22: // BLOCK_STMT: LBRACE RBRACE
#line 225 "yacc.y"
                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(new std::vector<StmtNode*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 22: // VAR_DECL_STMT: VAR_DECLARATION SEMICOLON
#line 222 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new VarDeclStmt(yystack_[1].value.as < FE::AST::VarDeclaration* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1224 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 23: // BLOCK_STMT: LBRACE STMT_LIST RBRACE
#line 228 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
=======
  case 23: // BLOCK_STMT: LBRACE RBRACE
#line 228 "yacc.y"
                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(new std::vector<StmtNode*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1232 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 24: // FUNC_BODY: LBRACE RBRACE
#line 234 "yacc.y"
                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(new std::vector<StmtNode*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 24: // BLOCK_STMT: LBRACE STMT_LIST RBRACE
#line 231 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1240 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 25: // FUNC_BODY: LBRACE STMT_LIST RBRACE
#line 237 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
=======
  case 25: // FUNC_BODY: LBRACE RBRACE
#line 237 "yacc.y"
                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(new std::vector<StmtNode*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1248 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 26: // FUNC_DECL_STMT: TYPE IDENT LPAREN PARAM_DECLARATOR_LIST RPAREN FUNC_BODY
#line 243 "yacc.y"
=======
  case 26: // FUNC_BODY: LBRACE STMT_LIST RBRACE
#line 240 "yacc.y"
                              {
        yylhs.value.as < FE::AST::StmtNode* > () = new BlockStmt(yystack_[1].value.as < std::vector<FE::AST::StmtNode*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
    }
#line 1256 "yacc.tab.c"
    break;

  case 27: // FUNC_DECL_STMT: TYPE IDENT LPAREN PARAM_DECLARATOR_LIST RPAREN FUNC_BODY
#line 246 "yacc.y"
>>>>>>> yacc二义性
                                                             {
        Entry* entry = Entry::getEntry(yystack_[4].value.as < std::string > ());
        yylhs.value.as < FE::AST::StmtNode* > () = new FuncDeclStmt(yystack_[5].value.as < FE::AST::Type* > (), entry, yystack_[2].value.as < std::vector<FE::AST::ParamDeclarator*>* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[5].location.begin.line, yystack_[5].location.begin.column);
    }
<<<<<<< HEAD
#line 1257 "yacc.tab.c"
    break;

  case 27: // FOR_STMT: FOR LPAREN VAR_DECLARATION SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 250 "yacc.y"
=======
#line 1265 "yacc.tab.c"
    break;

  case 28: // FOR_STMT: FOR LPAREN VAR_DECLARATION SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 253 "yacc.y"
>>>>>>> yacc二义性
                                                                         {
        VarDeclStmt* initStmt = new VarDeclStmt(yystack_[6].value.as < FE::AST::VarDeclaration* > (), yystack_[6].location.begin.line, yystack_[6].location.begin.column);
        yylhs.value.as < FE::AST::StmtNode* > () = new ForStmt(initStmt, yystack_[4].value.as < FE::AST::ExprNode* > (), yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[8].location.begin.line, yystack_[8].location.begin.column);
    }
<<<<<<< HEAD
#line 1266 "yacc.tab.c"
    break;

  case 28: // FOR_STMT: FOR LPAREN EXPR SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 254 "yacc.y"
=======
#line 1274 "yacc.tab.c"
    break;

  case 29: // FOR_STMT: FOR LPAREN EXPR SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 257 "yacc.y"
>>>>>>> yacc二义性
                                                                {
        StmtNode* initStmt = new ExprStmt(yystack_[6].value.as < FE::AST::ExprNode* > (), yystack_[6].value.as < FE::AST::ExprNode* > ()->line_num, yystack_[6].value.as < FE::AST::ExprNode* > ()->col_num);
        yylhs.value.as < FE::AST::StmtNode* > () = new ForStmt(initStmt, yystack_[4].value.as < FE::AST::ExprNode* > (), yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[8].location.begin.line, yystack_[8].location.begin.column);
    }
<<<<<<< HEAD
#line 1275 "yacc.tab.c"
    break;

  case 29: // IF_STMT: IF LPAREN EXPR RPAREN STMT
#line 261 "yacc.y"
                                          {
        yylhs.value.as < FE::AST::StmtNode* > () = new IfStmt(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), nullptr, yystack_[4].location.begin.line, yystack_[4].location.begin.column);
    }
#line 1283 "yacc.tab.c"
    break;

  case 30: // IF_STMT: IF LPAREN EXPR RPAREN STMT ELSE STMT
#line 264 "yacc.y"
                                           {
        yylhs.value.as < FE::AST::StmtNode* > () = new IfStmt(yystack_[4].value.as < FE::AST::ExprNode* > (), yystack_[2].value.as < FE::AST::StmtNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[6].location.begin.line, yystack_[6].location.begin.column);
=======
#line 1283 "yacc.tab.c"
    break;

  case 30: // IF_STMT: IF LPAREN EXPR RPAREN STMT
#line 264 "yacc.y"
                                          {
        yylhs.value.as < FE::AST::StmtNode* > () = new IfStmt(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), nullptr, yystack_[4].location.begin.line, yystack_[4].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1291 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 31: // WHILE_STMT: WHILE LPAREN EXPR RPAREN STMT
#line 270 "yacc.y"
                                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new WhileStmt(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[4].location.begin.line, yystack_[4].location.begin.column);
=======
  case 31: // IF_STMT: IF LPAREN EXPR RPAREN STMT ELSE STMT
#line 267 "yacc.y"
                                           {
        yylhs.value.as < FE::AST::StmtNode* > () = new IfStmt(yystack_[4].value.as < FE::AST::ExprNode* > (), yystack_[2].value.as < FE::AST::StmtNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[6].location.begin.line, yystack_[6].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1299 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 32: // RETURN_STMT: RETURN SEMICOLON
#line 276 "yacc.y"
                     {
        yylhs.value.as < FE::AST::StmtNode* > () = new ReturnStmt(nullptr, yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 32: // WHILE_STMT: WHILE LPAREN EXPR RPAREN STMT
#line 273 "yacc.y"
                                  {
        yylhs.value.as < FE::AST::StmtNode* > () = new WhileStmt(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::StmtNode* > (), yystack_[4].location.begin.line, yystack_[4].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1307 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 33: // RETURN_STMT: RETURN EXPR SEMICOLON
#line 279 "yacc.y"
                            {
        yylhs.value.as < FE::AST::StmtNode* > () = new ReturnStmt(yystack_[1].value.as < FE::AST::ExprNode* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
=======
  case 33: // RETURN_STMT: RETURN SEMICOLON
#line 279 "yacc.y"
                     {
        yylhs.value.as < FE::AST::StmtNode* > () = new ReturnStmt(nullptr, yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1315 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 34: // BREAK_STMT: BREAK SEMICOLON
#line 285 "yacc.y"
                    {
        yylhs.value.as < FE::AST::StmtNode* > () = new BreakStmt(yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 34: // RETURN_STMT: RETURN EXPR SEMICOLON
#line 282 "yacc.y"
                            {
        yylhs.value.as < FE::AST::StmtNode* > () = new ReturnStmt(yystack_[1].value.as < FE::AST::ExprNode* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1323 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 35: // PARAM_DECLARATOR: TYPE IDENT
#line 294 "yacc.y"
=======
  case 35: // BREAK_STMT: BREAK SEMICOLON
#line 288 "yacc.y"
                    {
        yylhs.value.as < FE::AST::StmtNode* > () = new BreakStmt(yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
#line 1331 "yacc.tab.c"
    break;

  case 36: // PARAM_DECLARATOR: TYPE IDENT
#line 297 "yacc.y"
>>>>>>> yacc二义性
               {
        Entry* entry = Entry::getEntry(yystack_[0].value.as < std::string > ());
        yylhs.value.as < FE::AST::ParamDeclarator* > () = new ParamDeclarator(yystack_[1].value.as < FE::AST::Type* > (), entry, nullptr, yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
<<<<<<< HEAD
#line 1332 "yacc.tab.c"
    break;

  case 36: // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET
#line 298 "yacc.y"
=======
#line 1340 "yacc.tab.c"
    break;

  case 37: // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET
#line 301 "yacc.y"
>>>>>>> yacc二义性
                                   {
        std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
        dim->emplace_back(new LiteralExpr(-1, yystack_[1].location.begin.line, yystack_[1].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[2].value.as < std::string > ());
        yylhs.value.as < FE::AST::ParamDeclarator* > () = new ParamDeclarator(yystack_[3].value.as < FE::AST::Type* > (), entry, dim, yystack_[3].location.begin.line, yystack_[3].location.begin.column);
    }
<<<<<<< HEAD
#line 1343 "yacc.tab.c"
    break;

  case 37: // PARAM_DECLARATOR: TYPE IDENT ARRAY_DIMENSION_EXPR_LIST
#line 304 "yacc.y"
=======
#line 1351 "yacc.tab.c"
    break;

  case 38: // PARAM_DECLARATOR: TYPE IDENT ARRAY_DIMENSION_EXPR_LIST
#line 307 "yacc.y"
>>>>>>> yacc二义性
                                           {
        Entry* entry = Entry::getEntry(yystack_[1].value.as < std::string > ());
        yylhs.value.as < FE::AST::ParamDeclarator* > () = new ParamDeclarator(yystack_[2].value.as < FE::AST::Type* > (), entry, yystack_[0].value.as < std::vector<FE::AST::ExprNode*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
     }
<<<<<<< HEAD
#line 1352 "yacc.tab.c"
    break;

  case 38: // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET ARRAY_DIMENSION_EXPR_LIST
#line 308 "yacc.y"
=======
#line 1360 "yacc.tab.c"
    break;

  case 39: // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET ARRAY_DIMENSION_EXPR_LIST
#line 311 "yacc.y"
>>>>>>> yacc二义性
                                                             {
        auto dims = yystack_[0].value.as < std::vector<FE::AST::ExprNode*>* > ();
        dims->insert(dims->begin(), new LiteralExpr(-1, yystack_[2].location.begin.line, yystack_[2].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[3].value.as < std::string > ());
        yylhs.value.as < FE::AST::ParamDeclarator* > () = new ParamDeclarator(yystack_[4].value.as < FE::AST::Type* > (), entry, dims, yystack_[4].location.begin.line, yystack_[4].location.begin.column);
    }
<<<<<<< HEAD
#line 1363 "yacc.tab.c"
    break;

  case 39: // PARAM_DECLARATOR_LIST: %empty
#line 318 "yacc.y"
                {
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > () = new std::vector<ParamDeclarator*>();
    }
#line 1371 "yacc.tab.c"
    break;

  case 40: // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR
#line 321 "yacc.y"
=======
#line 1371 "yacc.tab.c"
    break;

  case 40: // PARAM_DECLARATOR_LIST: %empty
#line 321 "yacc.y"
                {
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > () = new std::vector<ParamDeclarator*>();
    }
#line 1379 "yacc.tab.c"
    break;

  case 41: // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR
#line 324 "yacc.y"
>>>>>>> yacc二义性
                       {
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > () = new std::vector<ParamDeclarator*>();
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > ()->push_back(yystack_[0].value.as < FE::AST::ParamDeclarator* > ());
    }
<<<<<<< HEAD
#line 1380 "yacc.tab.c"
    break;

  case 41: // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR_LIST COMMA PARAM_DECLARATOR
#line 325 "yacc.y"
=======
#line 1388 "yacc.tab.c"
    break;

  case 42: // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR_LIST COMMA PARAM_DECLARATOR
#line 328 "yacc.y"
>>>>>>> yacc二义性
                                                   {
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > () = yystack_[2].value.as < std::vector<FE::AST::ParamDeclarator*>* > ();
        yylhs.value.as < std::vector<FE::AST::ParamDeclarator*>* > ()->push_back(yystack_[0].value.as < FE::AST::ParamDeclarator* > ());
    }
<<<<<<< HEAD
#line 1389 "yacc.tab.c"
    break;

  case 42: // VAR_DECLARATOR: LEFT_VAL_EXPR
#line 332 "yacc.y"
                  {
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(yystack_[0].value.as < FE::AST::ExprNode* > (), nullptr, yystack_[0].location.begin.line, yystack_[0].location.begin.column);
    }
#line 1397 "yacc.tab.c"
    break;

  case 43: // VAR_DECLARATOR: LEFT_VAL_EXPR ASSIGN INITIALIZER
#line 335 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::InitDecl* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
=======
#line 1397 "yacc.tab.c"
    break;

  case 43: // VAR_DECLARATOR: LEFT_VAL_EXPR
#line 335 "yacc.y"
                  {
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(yystack_[0].value.as < FE::AST::ExprNode* > (), nullptr, yystack_[0].location.begin.line, yystack_[0].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1405 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 44: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET
#line 338 "yacc.y"
=======
  case 44: // VAR_DECLARATOR: LEFT_VAL_EXPR ASSIGN INITIALIZER
#line 338 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::InitDecl* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
    }
#line 1413 "yacc.tab.c"
    break;

  case 45: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET
#line 341 "yacc.y"
>>>>>>> yacc二义性
                              {
        auto dims = new std::vector<ExprNode*>();
        dims->emplace_back(new LiteralExpr(-1, yystack_[1].location.begin.line, yystack_[1].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[2].value.as < std::string > ());
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(new LeftValExpr(entry, dims, yystack_[2].location.begin.line, yystack_[2].location.begin.column), nullptr, yystack_[2].location.begin.line,
            yystack_[2].location.begin.column);
    }
<<<<<<< HEAD
#line 1417 "yacc.tab.c"
    break;

  case 45: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET ARRAY_DIMENSION_EXPR_LIST
#line 345 "yacc.y"
                                                        {
        auto dims = yystack_[0].value.as < std::vector<FE::AST::ExprNode*>* > (); // 已有更多维度
        dims->insert(dims->begin(), new LiteralExpr(-1, yystack_[2].location.begin.line, yystack_[2].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[3].value.as < std::string > ());
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(new LeftValExpr(entry, dims, yystack_[3].location.begin.line, yystack_[3].location.begin.column), nullptr, yystack_[3].location.begin.line,
            yystack_[3].location.begin.column);
    }
#line 1429 "yacc.tab.c"
    break;

  case 46: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET ASSIGN INITIALIZER
#line 352 "yacc.y"
=======
#line 1425 "yacc.tab.c"
    break;

  case 46: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET ASSIGN INITIALIZER
#line 348 "yacc.y"
>>>>>>> yacc二义性
                                                 {
        auto dims = new std::vector<ExprNode*>();
        dims->emplace_back(new LiteralExpr(-1, yystack_[3].location.begin.line, yystack_[3].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[4].value.as < std::string > ());
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(new LeftValExpr(entry, dims, yystack_[4].location.begin.line, yystack_[4].location.begin.column), yystack_[0].value.as < FE::AST::InitDecl* > (), yystack_[4].location.begin.line,
            yystack_[4].location.begin.column);
    }
<<<<<<< HEAD
#line 1441 "yacc.tab.c"
    break;

  case 47: // VAR_DECLARATOR: IDENT LBRACKET RBRACKET ARRAY_DIMENSION_EXPR_LIST ASSIGN INITIALIZER
#line 359 "yacc.y"
                                                                           {
        auto dims = yystack_[2].value.as < std::vector<FE::AST::ExprNode*>* > ();
        dims->insert(dims->begin(), new LiteralExpr(-1, yystack_[4].location.begin.line, yystack_[4].location.begin.column));
        Entry* entry = Entry::getEntry(yystack_[5].value.as < std::string > ());
        yylhs.value.as < FE::AST::VarDeclarator* > () = new VarDeclarator(new LeftValExpr(entry, dims, yystack_[5].location.begin.line, yystack_[5].location.begin.column), yystack_[0].value.as < FE::AST::InitDecl* > (), yystack_[5].location.begin.line,
            yystack_[5].location.begin.column);
    }
#line 1453 "yacc.tab.c"
    break;

  case 48: // VAR_DECLARATOR_LIST: VAR_DECLARATOR
#line 369 "yacc.y"
=======
#line 1437 "yacc.tab.c"
    break;

  case 47: // VAR_DECLARATOR_LIST: VAR_DECLARATOR
#line 358 "yacc.y"
>>>>>>> yacc二义性
                   {
        yylhs.value.as < std::vector<FE::AST::VarDeclarator*>* > () = new std::vector<VarDeclarator*>();
        yylhs.value.as < std::vector<FE::AST::VarDeclarator*>* > ()->push_back(yystack_[0].value.as < FE::AST::VarDeclarator* > ());
    }
<<<<<<< HEAD
#line 1462 "yacc.tab.c"
    break;

  case 49: // VAR_DECLARATOR_LIST: VAR_DECLARATOR_LIST COMMA VAR_DECLARATOR
#line 373 "yacc.y"
=======
#line 1446 "yacc.tab.c"
    break;

  case 48: // VAR_DECLARATOR_LIST: VAR_DECLARATOR_LIST COMMA VAR_DECLARATOR
#line 362 "yacc.y"
>>>>>>> yacc二义性
                                               {
        yylhs.value.as < std::vector<FE::AST::VarDeclarator*>* > () = yystack_[2].value.as < std::vector<FE::AST::VarDeclarator*>* > ();
        yylhs.value.as < std::vector<FE::AST::VarDeclarator*>* > ()->push_back(yystack_[0].value.as < FE::AST::VarDeclarator* > ());
    }
<<<<<<< HEAD
#line 1471 "yacc.tab.c"
    break;

  case 50: // INITIALIZER: NOCOMMA_EXPR
#line 380 "yacc.y"
                 {
        yylhs.value.as < FE::AST::InitDecl* > () = new Initializer(yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
=======
#line 1455 "yacc.tab.c"
    break;

  case 49: // INITIALIZER: NOCOMMA_EXPR
#line 369 "yacc.y"
                 {
        yylhs.value.as < FE::AST::InitDecl* > () = new Initializer(yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
    }
#line 1463 "yacc.tab.c"
    break;

  case 50: // INITIALIZER: LBRACE RBRACE
#line 372 "yacc.y"
                    {
        yylhs.value.as < FE::AST::InitDecl* > () = new InitializerList(new std::vector<InitDecl*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
#line 1471 "yacc.tab.c"
    break;

  case 51: // INITIALIZER: LBRACE INITIALIZER_LIST RBRACE
#line 375 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::InitDecl* > () = new InitializerList(yystack_[1].value.as < std::vector<FE::AST::InitDecl*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1479 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 51: // INITIALIZER: LBRACE RBRACE
#line 383 "yacc.y"
                    {
        yylhs.value.as < FE::AST::InitDecl* > () = new InitializerList(new std::vector<InitDecl*>(), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
#line 1487 "yacc.tab.c"
    break;

  case 52: // INITIALIZER: LBRACE INITIALIZER_LIST RBRACE
#line 386 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::InitDecl* > () = new InitializerList(yystack_[1].value.as < std::vector<FE::AST::InitDecl*>* > (), yystack_[2].location.begin.line, yystack_[2].location.begin.column);
    }
#line 1495 "yacc.tab.c"
    break;

  case 53: // INITIALIZER_LIST: INITIALIZER
#line 392 "yacc.y"
=======
  case 52: // INITIALIZER_LIST: INITIALIZER
#line 381 "yacc.y"
>>>>>>> yacc二义性
                {
        yylhs.value.as < std::vector<FE::AST::InitDecl*>* > () = new std::vector<InitDecl*>();
        yylhs.value.as < std::vector<FE::AST::InitDecl*>* > ()->push_back(yystack_[0].value.as < FE::AST::InitDecl* > ());
    }
<<<<<<< HEAD
#line 1504 "yacc.tab.c"
    break;

  case 54: // INITIALIZER_LIST: INITIALIZER_LIST COMMA INITIALIZER
#line 396 "yacc.y"
=======
#line 1488 "yacc.tab.c"
    break;

  case 53: // INITIALIZER_LIST: INITIALIZER_LIST COMMA INITIALIZER
#line 385 "yacc.y"
>>>>>>> yacc二义性
                                         {
        yylhs.value.as < std::vector<FE::AST::InitDecl*>* > () = yystack_[2].value.as < std::vector<FE::AST::InitDecl*>* > ();
        yylhs.value.as < std::vector<FE::AST::InitDecl*>* > ()->push_back(yystack_[0].value.as < FE::AST::InitDecl* > ());
    }
<<<<<<< HEAD
#line 1513 "yacc.tab.c"
    break;

  case 55: // ASSIGN_EXPR: LEFT_VAL_EXPR ASSIGN NOCOMMA_EXPR
#line 403 "yacc.y"
                                      {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::ASSIGN, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
#line 1521 "yacc.tab.c"
    break;

  case 56: // EXPR_LIST: NOCOMMA_EXPR
#line 409 "yacc.y"
=======
#line 1497 "yacc.tab.c"
    break;

  case 54: // ASSIGN_EXPR: LEFT_VAL_EXPR ASSIGN NOCOMMA_EXPR
#line 392 "yacc.y"
                                      {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::ASSIGN, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
#line 1505 "yacc.tab.c"
    break;

  case 55: // EXPR_LIST: NOCOMMA_EXPR
#line 398 "yacc.y"
>>>>>>> yacc二义性
                 {
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > () = new std::vector<ExprNode*>();
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
    }
<<<<<<< HEAD
#line 1530 "yacc.tab.c"
    break;

  case 57: // EXPR_LIST: EXPR_LIST COMMA NOCOMMA_EXPR
#line 413 "yacc.y"
=======
#line 1514 "yacc.tab.c"
    break;

  case 56: // EXPR_LIST: EXPR_LIST COMMA NOCOMMA_EXPR
#line 402 "yacc.y"
>>>>>>> yacc二义性
                                   {
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > () = yystack_[2].value.as < std::vector<FE::AST::ExprNode*>* > ();
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
    }
<<<<<<< HEAD
#line 1539 "yacc.tab.c"
    break;

  case 58: // EXPR: NOCOMMA_EXPR
#line 420 "yacc.y"
                 {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1547 "yacc.tab.c"
    break;

  case 59: // EXPR: EXPR COMMA NOCOMMA_EXPR
#line 423 "yacc.y"
=======
#line 1523 "yacc.tab.c"
    break;

  case 57: // EXPR: NOCOMMA_EXPR
#line 409 "yacc.y"
                 {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1531 "yacc.tab.c"
    break;

  case 58: // EXPR: EXPR COMMA NOCOMMA_EXPR
#line 412 "yacc.y"
>>>>>>> yacc二义性
                              {
        if (yystack_[2].value.as < FE::AST::ExprNode* > ()->isCommaExpr()) {
            CommaExpr* ce = static_cast<CommaExpr*>(yystack_[2].value.as < FE::AST::ExprNode* > ());
            ce->exprs->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
            yylhs.value.as < FE::AST::ExprNode* > () = ce;
        } else {
            auto vec = new std::vector<ExprNode*>();
            vec->push_back(yystack_[2].value.as < FE::AST::ExprNode* > ());
            vec->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
            yylhs.value.as < FE::AST::ExprNode* > () = new CommaExpr(vec, yystack_[2].value.as < FE::AST::ExprNode* > ()->line_num, yystack_[2].value.as < FE::AST::ExprNode* > ()->col_num);
        }
    }
<<<<<<< HEAD
#line 1564 "yacc.tab.c"
    break;

  case 60: // NOCOMMA_EXPR: LOGICAL_OR_EXPR
#line 438 "yacc.y"
                    {
=======
#line 1548 "yacc.tab.c"
    break;

  case 59: // NOCOMMA_EXPR: LOGICAL_OR_EXPR
#line 427 "yacc.y"
                    {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1556 "yacc.tab.c"
    break;

  case 60: // NOCOMMA_EXPR: ASSIGN_EXPR
#line 430 "yacc.y"
                  {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1564 "yacc.tab.c"
    break;

  case 61: // LOGICAL_OR_EXPR: LOGICAL_AND_EXPR
#line 436 "yacc.y"
                     {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1572 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 61: // NOCOMMA_EXPR: ASSIGN_EXPR
#line 441 "yacc.y"
                  {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 62: // LOGICAL_OR_EXPR: LOGICAL_OR_EXPR LOGICAL_OR LOGICAL_AND_EXPR
#line 439 "yacc.y"
                                                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::OR, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1580 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 62: // LOGICAL_OR_EXPR: LOGICAL_AND_EXPR
#line 447 "yacc.y"
                     {
=======
  case 63: // LOGICAL_AND_EXPR: EQUALITY_EXPR
#line 445 "yacc.y"
                  {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1588 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 63: // LOGICAL_OR_EXPR: LOGICAL_OR_EXPR LOGICAL_OR LOGICAL_AND_EXPR
#line 450 "yacc.y"
                                                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::OR, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 64: // LOGICAL_AND_EXPR: LOGICAL_AND_EXPR LOGICAL_AND EQUALITY_EXPR
#line 448 "yacc.y"
                                                 {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::AND, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1596 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 64: // LOGICAL_AND_EXPR: EQUALITY_EXPR
#line 456 "yacc.y"
                  {
=======
  case 65: // EQUALITY_EXPR: RELATIONAL_EXPR
#line 454 "yacc.y"
                    {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1604 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 65: // LOGICAL_AND_EXPR: LOGICAL_AND_EXPR LOGICAL_AND EQUALITY_EXPR
#line 459 "yacc.y"
                                                 {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::AND, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 66: // EQUALITY_EXPR: EQUALITY_EXPR EQ RELATIONAL_EXPR
#line 457 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::EQ, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1612 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 66: // EQUALITY_EXPR: RELATIONAL_EXPR
#line 465 "yacc.y"
                    {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 67: // EQUALITY_EXPR: EQUALITY_EXPR NE RELATIONAL_EXPR
#line 460 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::NEQ, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1620 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 67: // EQUALITY_EXPR: EQUALITY_EXPR EQ RELATIONAL_EXPR
#line 468 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::EQ, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 68: // RELATIONAL_EXPR: ADDSUB_EXPR
#line 466 "yacc.y"
                {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1628 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 68: // EQUALITY_EXPR: EQUALITY_EXPR NE RELATIONAL_EXPR
#line 471 "yacc.y"
                                       {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::NEQ, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 69: // RELATIONAL_EXPR: RELATIONAL_EXPR LT ADDSUB_EXPR
#line 469 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::LT, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1636 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 69: // RELATIONAL_EXPR: ADDSUB_EXPR
#line 477 "yacc.y"
                {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 70: // RELATIONAL_EXPR: RELATIONAL_EXPR LE ADDSUB_EXPR
#line 472 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::LE, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1644 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 70: // RELATIONAL_EXPR: RELATIONAL_EXPR LT ADDSUB_EXPR
#line 480 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::LT, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 71: // RELATIONAL_EXPR: RELATIONAL_EXPR GT ADDSUB_EXPR
#line 475 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::GT, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1652 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 71: // RELATIONAL_EXPR: RELATIONAL_EXPR LE ADDSUB_EXPR
#line 483 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::LE, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 72: // RELATIONAL_EXPR: RELATIONAL_EXPR GE ADDSUB_EXPR
#line 478 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::GE, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1660 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 72: // RELATIONAL_EXPR: RELATIONAL_EXPR GT ADDSUB_EXPR
#line 486 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::GT, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 73: // ADDSUB_EXPR: MULDIV_EXPR
#line 484 "yacc.y"
                {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1668 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 73: // RELATIONAL_EXPR: RELATIONAL_EXPR GE ADDSUB_EXPR
#line 489 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::GE, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 74: // ADDSUB_EXPR: ADDSUB_EXPR PLUS MULDIV_EXPR
#line 487 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::ADD, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1676 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 74: // ADDSUB_EXPR: MULDIV_EXPR
#line 495 "yacc.y"
                {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 75: // ADDSUB_EXPR: ADDSUB_EXPR MINUS MULDIV_EXPR
#line 490 "yacc.y"
                                    {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::SUB, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1684 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 75: // ADDSUB_EXPR: ADDSUB_EXPR PLUS MULDIV_EXPR
#line 498 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::ADD, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 76: // MULDIV_EXPR: UNARY_EXPR
#line 496 "yacc.y"
               {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1692 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 76: // ADDSUB_EXPR: ADDSUB_EXPR MINUS MULDIV_EXPR
#line 501 "yacc.y"
                                    {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::SUB, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 77: // MULDIV_EXPR: MULDIV_EXPR STAR UNARY_EXPR
#line 499 "yacc.y"
                                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::MUL, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1700 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 77: // MULDIV_EXPR: UNARY_EXPR
#line 507 "yacc.y"
               {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 78: // MULDIV_EXPR: MULDIV_EXPR SLASH UNARY_EXPR
#line 502 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::DIV, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1708 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 78: // MULDIV_EXPR: MULDIV_EXPR STAR UNARY_EXPR
#line 510 "yacc.y"
                                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::MUL, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 79: // MULDIV_EXPR: MULDIV_EXPR PERCENT UNARY_EXPR
#line 505 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::MOD, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1716 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 79: // MULDIV_EXPR: MULDIV_EXPR SLASH UNARY_EXPR
#line 513 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::DIV, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 80: // UNARY_EXPR: BASIC_EXPR
#line 511 "yacc.y"
               {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1724 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 80: // MULDIV_EXPR: MULDIV_EXPR PERCENT UNARY_EXPR
#line 516 "yacc.y"
                                     {
        yylhs.value.as < FE::AST::ExprNode* > () = new BinaryExpr(Operator::MOD, yystack_[2].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
=======
  case 81: // UNARY_EXPR: UNARY_OP UNARY_EXPR
#line 514 "yacc.y"
                          {
        yylhs.value.as < FE::AST::ExprNode* > () = new UnaryExpr(yystack_[1].value.as < FE::AST::Operator > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > ()->line_num, yystack_[0].value.as < FE::AST::ExprNode* > ()->col_num);
>>>>>>> yacc二义性
    }
#line 1732 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 81: // UNARY_EXPR: BASIC_EXPR
#line 522 "yacc.y"
               {
=======
  case 82: // BASIC_EXPR: LITERAL_EXPR
#line 520 "yacc.y"
                 {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1740 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 82: // UNARY_EXPR: UNARY_OP UNARY_EXPR
#line 525 "yacc.y"
                          {
        yylhs.value.as < FE::AST::ExprNode* > () = new UnaryExpr(yystack_[1].value.as < FE::AST::Operator > (), yystack_[0].value.as < FE::AST::ExprNode* > (), yystack_[0].value.as < FE::AST::ExprNode* > ()->line_num, yystack_[0].value.as < FE::AST::ExprNode* > ()->col_num);
=======
  case 83: // BASIC_EXPR: LEFT_VAL_EXPR
#line 523 "yacc.y"
                    {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1748 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 83: // BASIC_EXPR: LITERAL_EXPR
#line 531 "yacc.y"
                 {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
=======
  case 84: // BASIC_EXPR: LPAREN EXPR RPAREN
#line 526 "yacc.y"
                         {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[1].value.as < FE::AST::ExprNode* > ();
>>>>>>> yacc二义性
    }
#line 1756 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 84: // BASIC_EXPR: LEFT_VAL_EXPR
#line 534 "yacc.y"
                    {
=======
  case 85: // BASIC_EXPR: FUNC_CALL_EXPR
#line 529 "yacc.y"
                     {
>>>>>>> yacc二义性
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1764 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 85: // BASIC_EXPR: LPAREN EXPR RPAREN
#line 537 "yacc.y"
                         {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[1].value.as < FE::AST::ExprNode* > ();
    }
#line 1772 "yacc.tab.c"
    break;

  case 86: // BASIC_EXPR: FUNC_CALL_EXPR
#line 540 "yacc.y"
                     {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[0].value.as < FE::AST::ExprNode* > ();
    }
#line 1780 "yacc.tab.c"
    break;

  case 87: // FUNC_CALL_EXPR: IDENT LPAREN RPAREN
#line 546 "yacc.y"
=======
  case 86: // FUNC_CALL_EXPR: IDENT LPAREN RPAREN
#line 535 "yacc.y"
>>>>>>> yacc二义性
                        {
        std::string funcName = yystack_[2].value.as < std::string > ();
        if (funcName != "starttime" && funcName != "stoptime")
        {
            Entry* entry = Entry::getEntry(funcName);
            yylhs.value.as < FE::AST::ExprNode* > () = new CallExpr(entry, nullptr, yystack_[2].location.begin.line, yystack_[2].location.begin.column);
        }
        else
        {    
            funcName = "_sysy_" + funcName;
            std::vector<ExprNode*>* args = new std::vector<ExprNode*>();
            args->emplace_back(new LiteralExpr(static_cast<int>(yystack_[2].location.begin.line), yystack_[2].location.begin.line, yystack_[2].location.begin.column));
            yylhs.value.as < FE::AST::ExprNode* > () = new CallExpr(Entry::getEntry(funcName), args, yystack_[2].location.begin.line, yystack_[2].location.begin.column);
        }
    }
<<<<<<< HEAD
#line 1800 "yacc.tab.c"
    break;

  case 88: // FUNC_CALL_EXPR: IDENT LPAREN EXPR_LIST RPAREN
#line 561 "yacc.y"
=======
#line 1784 "yacc.tab.c"
    break;

  case 87: // FUNC_CALL_EXPR: IDENT LPAREN EXPR_LIST RPAREN
#line 550 "yacc.y"
>>>>>>> yacc二义性
                                    {
        Entry* entry = Entry::getEntry(yystack_[3].value.as < std::string > ());
        yylhs.value.as < FE::AST::ExprNode* > () = new CallExpr(entry, yystack_[1].value.as < std::vector<FE::AST::ExprNode*>* > (), yystack_[3].location.begin.line, yystack_[3].location.begin.column);
    }
<<<<<<< HEAD
#line 1809 "yacc.tab.c"
    break;

  case 89: // ARRAY_DIMENSION_EXPR: LBRACKET NOCOMMA_EXPR RBRACKET
#line 568 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[1].value.as < FE::AST::ExprNode* > ();
    }
#line 1817 "yacc.tab.c"
    break;

  case 90: // ARRAY_DIMENSION_EXPR_LIST: ARRAY_DIMENSION_EXPR
#line 574 "yacc.y"
=======
#line 1793 "yacc.tab.c"
    break;

  case 88: // ARRAY_DIMENSION_EXPR: LBRACKET NOCOMMA_EXPR RBRACKET
#line 557 "yacc.y"
                                   {
        yylhs.value.as < FE::AST::ExprNode* > () = yystack_[1].value.as < FE::AST::ExprNode* > ();
    }
#line 1801 "yacc.tab.c"
    break;

  case 89: // ARRAY_DIMENSION_EXPR_LIST: ARRAY_DIMENSION_EXPR
#line 563 "yacc.y"
>>>>>>> yacc二义性
                         {
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > () = new std::vector<ExprNode*>();
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
    }
<<<<<<< HEAD
#line 1826 "yacc.tab.c"
    break;

  case 91: // ARRAY_DIMENSION_EXPR_LIST: ARRAY_DIMENSION_EXPR_LIST ARRAY_DIMENSION_EXPR
#line 578 "yacc.y"
=======
#line 1810 "yacc.tab.c"
    break;

  case 90: // ARRAY_DIMENSION_EXPR_LIST: ARRAY_DIMENSION_EXPR_LIST ARRAY_DIMENSION_EXPR
#line 567 "yacc.y"
>>>>>>> yacc二义性
                                                     {
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > () = yystack_[1].value.as < std::vector<FE::AST::ExprNode*>* > ();
        yylhs.value.as < std::vector<FE::AST::ExprNode*>* > ()->push_back(yystack_[0].value.as < FE::AST::ExprNode* > ());
    }
<<<<<<< HEAD
#line 1835 "yacc.tab.c"
    break;

  case 92: // LEFT_VAL_EXPR: IDENT
#line 585 "yacc.y"
=======
#line 1819 "yacc.tab.c"
    break;

  case 91: // LEFT_VAL_EXPR: IDENT
#line 574 "yacc.y"
>>>>>>> yacc二义性
          {
        Entry* entry = Entry::getEntry(yystack_[0].value.as < std::string > ());
        yylhs.value.as < FE::AST::ExprNode* > () = new LeftValExpr(entry, nullptr, yystack_[0].location.begin.line, yystack_[0].location.begin.column);
    }
<<<<<<< HEAD
#line 1844 "yacc.tab.c"
    break;

  case 93: // LEFT_VAL_EXPR: IDENT ARRAY_DIMENSION_EXPR_LIST
#line 589 "yacc.y"
=======
#line 1828 "yacc.tab.c"
    break;

  case 92: // LEFT_VAL_EXPR: IDENT ARRAY_DIMENSION_EXPR_LIST
#line 578 "yacc.y"
>>>>>>> yacc二义性
                                      {
        Entry* entry = Entry::getEntry(yystack_[1].value.as < std::string > ());
        yylhs.value.as < FE::AST::ExprNode* > () = new LeftValExpr(entry, yystack_[0].value.as < std::vector<FE::AST::ExprNode*>* > (), yystack_[1].location.begin.line, yystack_[1].location.begin.column);
    }
<<<<<<< HEAD
#line 1853 "yacc.tab.c"
    break;

  case 94: // LITERAL_EXPR: INT_CONST
#line 596 "yacc.y"
              {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < int > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
=======
#line 1837 "yacc.tab.c"
    break;

  case 93: // LITERAL_EXPR: INT_CONST
#line 585 "yacc.y"
              {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < int > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
    }
#line 1845 "yacc.tab.c"
    break;

  case 94: // LITERAL_EXPR: LL_CONST
#line 588 "yacc.y"
               {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < long long > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
    }
#line 1853 "yacc.tab.c"
    break;

  case 95: // LITERAL_EXPR: FLOAT_CONST
#line 591 "yacc.y"
                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < float > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
>>>>>>> yacc二义性
    }
#line 1861 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 95: // LITERAL_EXPR: LL_CONST
#line 599 "yacc.y"
               {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < long long > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
=======
  case 96: // TYPE: INT
#line 597 "yacc.y"
        {
        yylhs.value.as < FE::AST::Type* > () = intType;
>>>>>>> yacc二义性
    }
#line 1869 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 96: // LITERAL_EXPR: FLOAT_CONST
#line 602 "yacc.y"
                  {
        yylhs.value.as < FE::AST::ExprNode* > () = new LiteralExpr(yystack_[0].value.as < float > (), yystack_[0].location.begin.line, yystack_[0].location.begin.column);
=======
  case 97: // TYPE: FLOAT
#line 600 "yacc.y"
            {
        yylhs.value.as < FE::AST::Type* > () = floatType;
>>>>>>> yacc二义性
    }
#line 1877 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 97: // TYPE: INT
#line 608 "yacc.y"
        {
        yylhs.value.as < FE::AST::Type* > () = intType;
=======
  case 98: // TYPE: VOID
#line 603 "yacc.y"
           {
        yylhs.value.as < FE::AST::Type* > () = voidType;
>>>>>>> yacc二义性
    }
#line 1885 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 98: // TYPE: FLOAT
#line 611 "yacc.y"
            {
        yylhs.value.as < FE::AST::Type* > () = floatType;
=======
  case 99: // UNARY_OP: PLUS
#line 609 "yacc.y"
         {
        yylhs.value.as < FE::AST::Operator > () = Operator::ADD;
>>>>>>> yacc二义性
    }
#line 1893 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 99: // TYPE: VOID
#line 614 "yacc.y"
           {
        yylhs.value.as < FE::AST::Type* > () = voidType;
=======
  case 100: // UNARY_OP: MINUS
#line 612 "yacc.y"
            {
        yylhs.value.as < FE::AST::Operator > () = Operator::SUB;
>>>>>>> yacc二义性
    }
#line 1901 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 100: // UNARY_OP: PLUS
#line 620 "yacc.y"
         {
        yylhs.value.as < FE::AST::Operator > () = Operator::ADD;
=======
  case 101: // UNARY_OP: NOT
#line 615 "yacc.y"
          {
        yylhs.value.as < FE::AST::Operator > () = Operator::NOT;
>>>>>>> yacc二义性
    }
#line 1909 "yacc.tab.c"
    break;

<<<<<<< HEAD
  case 101: // UNARY_OP: MINUS
#line 623 "yacc.y"
            {
        yylhs.value.as < FE::AST::Operator > () = Operator::SUB;
    }
#line 1917 "yacc.tab.c"
    break;

  case 102: // UNARY_OP: NOT
#line 626 "yacc.y"
          {
        yylhs.value.as < FE::AST::Operator > () = Operator::NOT;
    }
#line 1925 "yacc.tab.c"
    break;


#line 1929 "yacc.tab.c"
=======

#line 1913 "yacc.tab.c"
>>>>>>> yacc二义性

            default:
              break;
            }
        }
#if YY_EXCEPTIONS
      catch (const syntax_error& yyexc)
        {
          YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
          error (yyexc);
          YYERROR;
        }
#endif // YY_EXCEPTIONS
      YY_SYMBOL_PRINT ("-> $$ =", yylhs);
      yypop_ (yylen);
      yylen = 0;

      // Shift the result of the reduction.
      yypush_ (YY_NULLPTR, YY_MOVE (yylhs));
    }
    goto yynewstate;


  /*--------------------------------------.
  | yyerrlab -- here on detecting error.  |
  `--------------------------------------*/
  yyerrlab:
    // If not already recovering from an error, report this error.
    if (!yyerrstatus_)
      {
        ++yynerrs_;
        context yyctx (*this, yyla);
        std::string msg = yysyntax_error_ (yyctx);
        error (yyla.location, YY_MOVE (msg));
      }


    yyerror_range[1].location = yyla.location;
    if (yyerrstatus_ == 3)
      {
        /* If just tried and failed to reuse lookahead token after an
           error, discard it.  */

        // Return failure if at end of input.
        if (yyla.kind () == symbol_kind::S_YYEOF)
          YYABORT;
        else if (!yyla.empty ())
          {
            yy_destroy_ ("Error: discarding", yyla);
            yyla.clear ();
          }
      }

    // Else will try to reuse lookahead token after shifting the error token.
    goto yyerrlab1;


  /*---------------------------------------------------.
  | yyerrorlab -- error raised explicitly by YYERROR.  |
  `---------------------------------------------------*/
  yyerrorlab:
    /* Pacify compilers when the user code never invokes YYERROR and
       the label yyerrorlab therefore never appears in user code.  */
    if (false)
      YYERROR;

    /* Do not reclaim the symbols of the rule whose action triggered
       this YYERROR.  */
    yypop_ (yylen);
    yylen = 0;
    YY_STACK_PRINT ();
    goto yyerrlab1;


  /*-------------------------------------------------------------.
  | yyerrlab1 -- common code for both syntax error and YYERROR.  |
  `-------------------------------------------------------------*/
  yyerrlab1:
    yyerrstatus_ = 3;   // Each real token shifted decrements this.
    // Pop stack until we find a state that shifts the error token.
    for (;;)
      {
        yyn = yypact_[+yystack_[0].state];
        if (!yy_pact_value_is_default_ (yyn))
          {
            yyn += symbol_kind::S_YYerror;
            if (0 <= yyn && yyn <= yylast_
                && yycheck_[yyn] == symbol_kind::S_YYerror)
              {
                yyn = yytable_[yyn];
                if (0 < yyn)
                  break;
              }
          }

        // Pop the current state because it cannot handle the error token.
        if (yystack_.size () == 1)
          YYABORT;

        yyerror_range[1].location = yystack_[0].location;
        yy_destroy_ ("Error: popping", yystack_[0]);
        yypop_ ();
        YY_STACK_PRINT ();
      }
    {
      stack_symbol_type error_token;

      yyerror_range[2].location = yyla.location;
      YYLLOC_DEFAULT (error_token.location, yyerror_range, 2);

      // Shift the error token.
      error_token.state = state_type (yyn);
      yypush_ ("Shifting", YY_MOVE (error_token));
    }
    goto yynewstate;


  /*-------------------------------------.
  | yyacceptlab -- YYACCEPT comes here.  |
  `-------------------------------------*/
  yyacceptlab:
    yyresult = 0;
    goto yyreturn;


  /*-----------------------------------.
  | yyabortlab -- YYABORT comes here.  |
  `-----------------------------------*/
  yyabortlab:
    yyresult = 1;
    goto yyreturn;


  /*-----------------------------------------------------.
  | yyreturn -- parsing is finished, return the result.  |
  `-----------------------------------------------------*/
  yyreturn:
    if (!yyla.empty ())
      yy_destroy_ ("Cleanup: discarding lookahead", yyla);

    /* Do not reclaim the symbols of the rule whose action triggered
       this YYABORT or YYACCEPT.  */
    yypop_ (yylen);
    YY_STACK_PRINT ();
    while (1 < yystack_.size ())
      {
        yy_destroy_ ("Cleanup: popping", yystack_[0]);
        yypop_ ();
      }

    return yyresult;
  }
#if YY_EXCEPTIONS
    catch (...)
      {
        YYCDEBUG << "Exception caught: cleaning lookahead and stack\n";
        // Do not try to display the values of the reclaimed symbols,
        // as their printers might throw an exception.
        if (!yyla.empty ())
          yy_destroy_ (YY_NULLPTR, yyla);

        while (1 < yystack_.size ())
          {
            yy_destroy_ (YY_NULLPTR, yystack_[0]);
            yypop_ ();
          }
        throw;
      }
#endif // YY_EXCEPTIONS
  }

  void
   YaccParser ::error (const syntax_error& yyexc)
  {
    error (yyexc.location, yyexc.what ());
  }

  /* Return YYSTR after stripping away unnecessary quotes and
     backslashes, so that it's suitable for yyerror.  The heuristic is
     that double-quoting is unnecessary unless the string contains an
     apostrophe, a comma, or backslash (other than backslash-backslash).
     YYSTR is taken from yytname.  */
  std::string
   YaccParser ::yytnamerr_ (const char *yystr)
  {
    if (*yystr == '"')
      {
        std::string yyr;
        char const *yyp = yystr;

        for (;;)
          switch (*++yyp)
            {
            case '\'':
            case ',':
              goto do_not_strip_quotes;

            case '\\':
              if (*++yyp != '\\')
                goto do_not_strip_quotes;
              else
                goto append;

            append:
            default:
              yyr += *yyp;
              break;

            case '"':
              return yyr;
            }
      do_not_strip_quotes: ;
      }

    return yystr;
  }

  std::string
   YaccParser ::symbol_name (symbol_kind_type yysymbol)
  {
    return yytnamerr_ (yytname_[yysymbol]);
  }



  //  YaccParser ::context.
   YaccParser ::context::context (const  YaccParser & yyparser, const symbol_type& yyla)
    : yyparser_ (yyparser)
    , yyla_ (yyla)
  {}

  int
   YaccParser ::context::expected_tokens (symbol_kind_type yyarg[], int yyargn) const
  {
    // Actual number of expected tokens
    int yycount = 0;

    const int yyn = yypact_[+yyparser_.yystack_[0].state];
    if (!yy_pact_value_is_default_ (yyn))
      {
        /* Start YYX at -YYN if negative to avoid negative indexes in
           YYCHECK.  In other words, skip the first -YYN actions for
           this state because they are default actions.  */
        const int yyxbegin = yyn < 0 ? -yyn : 0;
        // Stay within bounds of both yycheck and yytname.
        const int yychecklim = yylast_ - yyn + 1;
        const int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
        for (int yyx = yyxbegin; yyx < yyxend; ++yyx)
          if (yycheck_[yyx + yyn] == yyx && yyx != symbol_kind::S_YYerror
              && !yy_table_value_is_error_ (yytable_[yyx + yyn]))
            {
              if (!yyarg)
                ++yycount;
              else if (yycount == yyargn)
                return 0;
              else
                yyarg[yycount++] = YY_CAST (symbol_kind_type, yyx);
            }
      }

    if (yyarg && yycount == 0 && 0 < yyargn)
      yyarg[0] = symbol_kind::S_YYEMPTY;
    return yycount;
  }






  int
   YaccParser ::yy_syntax_error_arguments_ (const context& yyctx,
                                                 symbol_kind_type yyarg[], int yyargn) const
  {
    /* There are many possibilities here to consider:
       - If this state is a consistent state with a default action, then
         the only way this function was invoked is if the default action
         is an error action.  In that case, don't check for expected
         tokens because there are none.
       - The only way there can be no lookahead present (in yyla) is
         if this state is a consistent state with a default action.
         Thus, detecting the absence of a lookahead is sufficient to
         determine that there is no unexpected or expected token to
         report.  In that case, just report a simple "syntax error".
       - Don't assume there isn't a lookahead just because this state is
         a consistent state with a default action.  There might have
         been a previous inconsistent state, consistent state with a
         non-default action, or user semantic action that manipulated
         yyla.  (However, yyla is currently not documented for users.)
       - Of course, the expected token list depends on states to have
         correct lookahead information, and it depends on the parser not
         to perform extra reductions after fetching a lookahead from the
         scanner and before detecting a syntax error.  Thus, state merging
         (from LALR or IELR) and default reductions corrupt the expected
         token list.  However, the list is correct for canonical LR with
         one exception: it will still contain any token that will not be
         accepted due to an error action in a later state.
    */

    if (!yyctx.lookahead ().empty ())
      {
        if (yyarg)
          yyarg[0] = yyctx.token ();
        int yyn = yyctx.expected_tokens (yyarg ? yyarg + 1 : yyarg, yyargn - 1);
        return yyn + 1;
      }
    return 0;
  }

  // Generate an error message.
  std::string
   YaccParser ::yysyntax_error_ (const context& yyctx) const
  {
    // Its maximum.
    enum { YYARGS_MAX = 5 };
    // Arguments of yyformat.
    symbol_kind_type yyarg[YYARGS_MAX];
    int yycount = yy_syntax_error_arguments_ (yyctx, yyarg, YYARGS_MAX);

    char const* yyformat = YY_NULLPTR;
    switch (yycount)
      {
#define YYCASE_(N, S)                         \
        case N:                               \
          yyformat = S;                       \
        break
      default: // Avoid compiler warnings.
        YYCASE_ (0, YY_("syntax error"));
        YYCASE_ (1, YY_("syntax error, unexpected %s"));
        YYCASE_ (2, YY_("syntax error, unexpected %s, expecting %s"));
        YYCASE_ (3, YY_("syntax error, unexpected %s, expecting %s or %s"));
        YYCASE_ (4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
        YYCASE_ (5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
      }

    std::string yyres;
    // Argument number.
    std::ptrdiff_t yyi = 0;
    for (char const* yyp = yyformat; *yyp; ++yyp)
      if (yyp[0] == '%' && yyp[1] == 's' && yyi < yycount)
        {
          yyres += symbol_name (yyarg[yyi++]);
          ++yyp;
        }
      else
        yyres += *yyp;
    return yyres;
  }


<<<<<<< HEAD
  const short  YaccParser ::yypact_ninf_ = -135;
=======
  const short  YaccParser ::yypact_ninf_ = -140;
>>>>>>> yacc二义性

  const signed char  YaccParser ::yytable_ninf_ = -1;

  const short
   YaccParser ::yypact_[] =
  {
<<<<<<< HEAD
     331,  -135,  -135,  -135,  -135,   -11,   -21,    17,    23,    43,
      62,   367,    -2,  -135,  -135,  -135,  -135,   459,   187,  -135,
    -135,  -135,    81,   146,  -135,  -135,  -135,    65,  -135,  -135,
    -135,  -135,  -135,  -135,  -135,  -135,  -135,    79,  -135,    48,
      66,    70,   -15,    82,    -1,  -135,  -135,  -135,    73,  -135,
     118,   459,   400,   459,  -135,   102,   459,   364,   459,  -135,
    -135,  -135,    93,   128,     4,  -135,   223,  -135,  -135,  -135,
    -135,  -135,   459,   459,   459,   459,   459,   459,   459,   459,
     459,   459,   459,   459,   459,   459,   459,    13,  -135,   112,
     109,  -135,  -135,  -135,    41,  -135,   114,  -135,    52,   120,
     100,   128,    56,  -135,   133,   112,  -135,  -135,  -135,    66,
      70,   -15,   -15,    82,    82,    82,    82,    -1,    -1,  -135,
    -135,  -135,  -135,    -2,   403,   128,   414,   459,  -135,  -135,
     331,   459,   459,   331,  -135,    63,   148,   -20,  -135,    61,
    -135,  -135,  -135,   152,   104,   108,  -135,    -2,   134,   135,
     414,   -19,  -135,  -135,    -9,   331,   459,   459,  -135,   259,
    -135,   448,   102,  -135,   414,   414,  -135,  -135,    71,    74,
    -135,   295,   102,  -135,  -135,   331,   331,  -135,   102,  -135,
    -135
=======
     292,  -140,  -140,  -140,  -140,    -2,    -9,    -3,     3,    14,
      17,    65,    11,  -140,  -140,  -140,  -140,   387,   148,  -140,
    -140,  -140,    16,   292,  -140,  -140,  -140,    57,  -140,  -140,
    -140,  -140,  -140,  -140,  -140,  -140,  -140,    51,  -140,    26,
      46,    44,   -27,    60,     8,  -140,  -140,  -140,    72,  -140,
      89,   387,   339,   387,  -140,    86,   387,    62,   387,  -140,
    -140,  -140,    76,   131,    47,  -140,   184,  -140,  -140,  -140,
    -140,  -140,   387,   387,   387,   387,   387,   387,   387,   387,
     387,   387,   387,   387,   387,   387,   387,    79,  -140,   128,
     122,  -140,  -140,  -140,    90,  -140,   129,  -140,    93,   139,
     108,   131,    94,  -140,   136,   128,  -140,  -140,  -140,    46,
      44,   -27,   -27,    60,    60,    60,    60,     8,     8,  -140,
    -140,  -140,  -140,    11,   328,   131,   373,   387,  -140,  -140,
     292,   387,   387,   292,  -140,   100,   157,   134,  -140,   325,
    -140,  -140,  -140,   163,   110,   113,  -140,    11,   145,   149,
     373,  -140,  -140,   -15,   292,   387,   387,  -140,   220,  -140,
     376,    86,  -140,   373,  -140,  -140,   101,   104,  -140,   256,
      86,  -140,   292,   292,  -140,    86,  -140,  -140
>>>>>>> yacc二义性
  };

  const signed char
   YaccParser ::yydefact_[] =
  {
<<<<<<< HEAD
       0,    94,    95,    96,    16,    92,     0,     0,     0,     0,
       0,     0,     0,    97,    98,    99,    15,     0,     0,   100,
     101,   102,     0,     0,     3,    14,     5,     0,     6,     8,
       7,     9,    10,    11,    12,    13,    61,     0,    58,    60,
      62,    64,    66,    69,    74,    77,    81,    86,    84,    83,
       0,     0,     0,     0,    90,    93,     0,     0,     0,    17,
      34,    32,     0,     0,     0,    22,     0,     1,     2,     4,
      21,    18,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    92,    48,    19,
      42,    82,    84,    87,     0,    56,     0,    91,     0,     0,
       0,     0,     0,    33,    92,    20,    85,    23,    59,    63,
      65,    67,    68,    70,    72,    71,    73,    75,    76,    78,
      79,    80,    55,    39,     0,     0,     0,     0,    88,    89,
       0,     0,     0,     0,    40,     0,     0,    44,    49,     0,
      43,    50,    57,    29,     0,     0,    31,     0,     0,    35,
       0,    45,    51,    53,     0,     0,     0,     0,    41,     0,
      26,     0,    37,    46,     0,     0,    52,    30,     0,     0,
      24,     0,    36,    47,    54,     0,     0,    25,    38,    27,
      28
=======
       0,    93,    94,    95,    17,    91,     0,     0,     0,     0,
       0,     0,     0,    96,    97,    98,    16,     0,     0,    99,
     100,   101,     0,     2,     4,    15,     6,     0,     7,     9,
       8,    10,    11,    12,    13,    14,    60,     0,    57,    59,
      61,    63,    65,    68,    73,    76,    80,    85,    83,    82,
       0,     0,     0,     0,    89,    92,     0,     0,     0,    18,
      35,    33,     0,     0,     0,    23,     0,     1,     3,     5,
      22,    19,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    91,    47,    20,
      43,    81,    83,    86,     0,    55,     0,    90,     0,     0,
       0,     0,     0,    34,    91,    21,    84,    24,    58,    62,
      64,    66,    67,    69,    71,    70,    72,    74,    75,    77,
      78,    79,    54,    40,     0,     0,     0,     0,    87,    88,
       0,     0,     0,     0,    41,     0,     0,    45,    48,     0,
      44,    49,    56,    30,     0,     0,    32,     0,     0,    36,
       0,    50,    52,     0,     0,     0,     0,    42,     0,    27,
       0,    38,    46,     0,    51,    31,     0,     0,    25,     0,
      37,    53,     0,     0,    26,    39,    28,    29
>>>>>>> yacc二义性
  };

  const short
   YaccParser ::yypgoto_[] =
  {
<<<<<<< HEAD
    -135,  -135,   -16,   -23,  -135,  -135,   115,  -135,  -135,  -135,
    -135,  -135,  -135,  -135,  -135,  -135,    27,  -135,    50,   113,
    -131,  -135,  -135,  -135,   -10,   -41,  -135,   105,   110,    60,
      -3,    59,   -12,  -135,  -135,   -50,  -134,   -22,  -135,    -8,
    -135
=======
    -140,  -140,   -17,   -23,  -140,  -140,   120,  -140,  -140,  -140,
    -140,  -140,  -140,  -140,  -140,  -140,    34,  -140,    59,   123,
    -131,  -140,  -140,  -140,    -8,   -46,  -140,   112,   116,    67,
     -57,    63,   -47,  -140,  -140,   -50,  -139,   -22,  -140,   -10,
    -140
>>>>>>> yacc二义性
  };

  const unsigned char
   YaccParser ::yydefgoto_[] =
  {
<<<<<<< HEAD
       0,    22,    23,    24,    25,    26,    27,    28,    29,   160,
      30,    31,    32,    33,    34,    35,   134,   135,    88,    89,
     140,   154,    36,    94,    37,    38,    39,    40,    41,    42,
=======
       0,    22,    23,    24,    25,    26,    27,    28,    29,   159,
      30,    31,    32,    33,    34,    35,   134,   135,    88,    89,
     140,   153,    36,    94,    37,    38,    39,    40,    41,    42,
>>>>>>> yacc二义性
      43,    44,    45,    46,    47,    54,    55,    48,    49,    50,
      51
  };

  const unsigned char
   YaccParser ::yytable_[] =
  {
<<<<<<< HEAD
      69,    62,    66,   151,    63,    97,    56,    64,   153,    53,
      53,    95,    96,   150,   164,   162,    52,   165,    53,   163,
      13,    14,    15,   166,    77,    78,    79,    80,    90,    92,
      72,   108,   106,   173,   174,    83,    84,    85,   178,    91,
     123,    90,   124,    69,    57,   122,    98,   100,   102,   101,
      58,    92,    92,    92,    92,    92,    92,    92,    92,    92,
      92,    92,    92,    92,     1,     2,     3,   127,    59,   128,
       5,   119,   120,   121,   113,   114,   115,   116,    72,    90,
     130,    67,    72,    96,   133,   141,   142,    60,    17,   147,
      70,   148,   139,   152,    73,    19,    20,    72,   141,   175,
      72,    97,   176,    90,    71,    72,    86,   143,    21,   141,
     146,    74,    97,    75,    76,   136,    81,    82,   103,    72,
      96,   144,   145,   141,   141,   132,    72,    87,    97,   156,
      72,    53,   167,   157,    72,   111,   112,   104,   125,   136,
     117,   118,   126,   171,   129,   131,   168,   169,    69,     1,
       2,     3,   179,   180,     4,     5,     6,   149,     7,     8,
       9,    10,   124,   155,   161,   159,    11,    12,    13,    14,
      15,    16,    99,    17,   158,   138,   105,    18,   109,     0,
      19,    20,     0,     0,   110,     0,     0,     0,     0,     0,
       1,     2,     3,    21,    68,     4,     5,     6,     0,     7,
       8,     9,    10,     0,     0,     0,     0,    11,    12,    13,
      14,    15,    16,     0,    17,     0,     0,     0,    18,    65,
       0,    19,    20,     0,     0,     0,     1,     2,     3,     0,
       0,     4,     5,     6,    21,     7,     8,     9,    10,     0,
       0,     0,     0,    11,    12,    13,    14,    15,    16,     0,
      17,     0,     0,     0,    18,   107,     0,    19,    20,     0,
       0,     0,     1,     2,     3,     0,     0,     4,     5,     6,
      21,     7,     8,     9,    10,     0,     0,     0,     0,    11,
      12,    13,    14,    15,    16,     0,    17,     0,     0,     0,
      18,   170,     0,    19,    20,     0,     0,     0,     1,     2,
       3,     0,     0,     4,     5,     6,    21,     7,     8,     9,
      10,     0,     0,     0,     0,    11,    12,    13,    14,    15,
      16,     0,    17,     0,     0,     0,    18,   177,     0,    19,
      20,     0,     0,     0,     1,     2,     3,     0,     0,     4,
       5,     6,    21,     7,     8,     9,    10,     0,     0,     0,
       0,    11,    12,    13,    14,    15,    16,     0,    17,     0,
       0,     0,    18,     0,     0,    19,    20,     1,     2,     3,
       1,     2,     3,     5,     0,     0,     5,     0,    21,     0,
       0,     0,     0,     0,     0,    12,    13,    14,    15,     0,
       0,    17,    61,     0,    17,     0,     0,     0,    19,    20,
       0,    19,    20,     1,     2,     3,     1,     2,     3,     5,
       0,    21,     5,     0,    21,     0,     0,     1,     2,     3,
       0,     0,     0,     5,     0,     0,     0,    17,    93,     0,
      17,     0,     0,   137,    19,    20,     0,    19,    20,     0,
       0,    17,     0,     0,     0,   139,     0,    21,    19,    20,
      21,     1,     2,     3,     0,     0,     0,     5,     0,     0,
       0,    21,     1,     2,     3,     0,     0,     0,     5,     0,
       0,     0,     0,     0,     0,    17,     0,     0,   172,     0,
       0,     0,    19,    20,     0,     0,    17,     0,     0,     0,
       0,     0,     0,    19,    20,    21,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    21
=======
      69,    66,    63,    62,    91,    97,    95,    96,   152,    64,
     161,   163,    77,    78,    79,    80,    67,   164,    56,   162,
     113,   114,   115,   116,    57,    52,   108,    53,    90,    92,
      58,   175,   171,    13,    14,    15,   119,   120,   121,    59,
     122,    90,    60,    69,    83,    84,    85,   101,    98,   100,
     102,    92,    92,    92,    92,    92,    92,    92,    92,    92,
      92,    92,    92,    92,    68,     1,     2,     3,     1,     2,
       3,     5,    73,    72,     5,   106,    71,    72,    96,    90,
     141,   142,    70,    12,    13,    14,    15,    75,    76,    17,
      61,    74,    17,   141,    81,    82,    19,    20,    87,    19,
      20,   103,    72,    90,   141,    86,   123,   143,   124,    21,
     146,    97,    21,   136,    96,    53,   127,   141,   128,    72,
      72,   130,   133,   144,   145,    97,   147,    72,   148,   172,
      72,   165,   173,   132,    72,   155,    72,   136,   156,    72,
     104,   169,   111,   112,   117,   118,    69,   166,   167,   176,
     177,     1,     2,     3,   125,   126,     4,     5,     6,   129,
       7,     8,     9,    10,   131,   124,   149,   150,    11,    12,
      13,    14,    15,    16,   154,    17,   158,    99,   160,    18,
      65,   157,    19,    20,   138,   109,   105,     1,     2,     3,
     110,     0,     4,     5,     6,    21,     7,     8,     9,    10,
       0,     0,     0,     0,    11,    12,    13,    14,    15,    16,
       0,    17,     0,     0,     0,    18,   107,     0,    19,    20,
       0,     0,     0,     1,     2,     3,     0,     0,     4,     5,
       6,    21,     7,     8,     9,    10,     0,     0,     0,     0,
      11,    12,    13,    14,    15,    16,     0,    17,     0,     0,
       0,    18,   168,     0,    19,    20,     0,     0,     0,     1,
       2,     3,     0,     0,     4,     5,     6,    21,     7,     8,
       9,    10,     0,     0,     0,     0,    11,    12,    13,    14,
      15,    16,     0,    17,     0,     0,     0,    18,   174,     0,
      19,    20,     0,     0,     0,     1,     2,     3,     0,     0,
       4,     5,     6,    21,     7,     8,     9,    10,     0,     0,
       0,     0,    11,    12,    13,    14,    15,    16,     0,    17,
       0,     0,     0,    18,     0,     0,    19,    20,     1,     2,
       3,     1,     2,     3,     5,     0,     0,     5,     0,    21,
       0,     0,     1,     2,     3,     0,     0,     0,     5,     0,
       0,     0,    17,     0,     0,    17,   139,   151,   137,    19,
      20,     0,    19,    20,     0,     0,    17,    93,     0,     0,
       0,     0,    21,    19,    20,    21,     1,     2,     3,     1,
       2,     3,     5,     0,     0,     5,    21,     0,     0,     0,
       1,     2,     3,     0,     0,     0,     5,     0,     0,     0,
      17,     0,     0,    17,   139,     0,   170,    19,    20,     0,
      19,    20,     0,     0,    17,     0,     0,     0,     0,     0,
      21,    19,    20,    21,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    21
>>>>>>> yacc二义性
  };

  const short
   YaccParser ::yycheck_[] =
  {
<<<<<<< HEAD
      23,    11,    18,   137,    12,    55,    27,    17,   139,    29,
      29,    52,    53,    33,    33,   149,    27,    26,    29,   150,
      22,    23,    24,    32,    39,    40,    41,    42,    50,    51,
      26,    72,    28,   164,   165,    36,    37,    38,   172,    51,
      27,    63,    29,    66,    27,    86,    56,    57,    58,    57,
      27,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,     3,     4,     5,    26,    25,    28,
       9,    83,    84,    85,    77,    78,    79,    80,    26,   101,
      28,     0,    26,   124,    28,   126,   127,    25,    27,    26,
      25,    28,    31,    32,    46,    34,    35,    26,   139,    28,
      26,   151,    28,   125,    25,    26,    33,   130,    47,   150,
     133,    45,   162,    43,    44,   123,    34,    35,    25,    26,
     161,   131,   132,   164,   165,    25,    26,     9,   178,    25,
      26,    29,   155,    25,    26,    75,    76,     9,    26,   147,
      81,    82,    33,   159,    30,    25,   156,   157,   171,     3,
       4,     5,   175,   176,     8,     9,    10,     9,    12,    13,
      14,    15,    29,    11,    29,    31,    20,    21,    22,    23,
      24,    25,    57,    27,   147,   125,    63,    31,    73,    -1,
      34,    35,    -1,    -1,    74,    -1,    -1,    -1,    -1,    -1,
       3,     4,     5,    47,    48,     8,     9,    10,    -1,    12,
      13,    14,    15,    -1,    -1,    -1,    -1,    20,    21,    22,
      23,    24,    25,    -1,    27,    -1,    -1,    -1,    31,    32,
      -1,    34,    35,    -1,    -1,    -1,     3,     4,     5,    -1,
      -1,     8,     9,    10,    47,    12,    13,    14,    15,    -1,
      -1,    -1,    -1,    20,    21,    22,    23,    24,    25,    -1,
      27,    -1,    -1,    -1,    31,    32,    -1,    34,    35,    -1,
      -1,    -1,     3,     4,     5,    -1,    -1,     8,     9,    10,
      47,    12,    13,    14,    15,    -1,    -1,    -1,    -1,    20,
      21,    22,    23,    24,    25,    -1,    27,    -1,    -1,    -1,
      31,    32,    -1,    34,    35,    -1,    -1,    -1,     3,     4,
       5,    -1,    -1,     8,     9,    10,    47,    12,    13,    14,
      15,    -1,    -1,    -1,    -1,    20,    21,    22,    23,    24,
      25,    -1,    27,    -1,    -1,    -1,    31,    32,    -1,    34,
      35,    -1,    -1,    -1,     3,     4,     5,    -1,    -1,     8,
       9,    10,    47,    12,    13,    14,    15,    -1,    -1,    -1,
      -1,    20,    21,    22,    23,    24,    25,    -1,    27,    -1,
      -1,    -1,    31,    -1,    -1,    34,    35,     3,     4,     5,
       3,     4,     5,     9,    -1,    -1,     9,    -1,    47,    -1,
      -1,    -1,    -1,    -1,    -1,    21,    22,    23,    24,    -1,
      -1,    27,    25,    -1,    27,    -1,    -1,    -1,    34,    35,
      -1,    34,    35,     3,     4,     5,     3,     4,     5,     9,
      -1,    47,     9,    -1,    47,    -1,    -1,     3,     4,     5,
      -1,    -1,    -1,     9,    -1,    -1,    -1,    27,    28,    -1,
      27,    -1,    -1,    30,    34,    35,    -1,    34,    35,    -1,
      -1,    27,    -1,    -1,    -1,    31,    -1,    47,    34,    35,
      47,     3,     4,     5,    -1,    -1,    -1,     9,    -1,    -1,
      -1,    47,     3,     4,     5,    -1,    -1,    -1,     9,    -1,
      -1,    -1,    -1,    -1,    -1,    27,    -1,    -1,    30,    -1,
      -1,    -1,    34,    35,    -1,    -1,    27,    -1,    -1,    -1,
      -1,    -1,    -1,    34,    35,    47,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    47
=======
      23,    18,    12,    11,    51,    55,    52,    53,   139,    17,
     149,    26,    39,    40,    41,    42,     0,    32,    27,   150,
      77,    78,    79,    80,    27,    27,    72,    29,    50,    51,
      27,   170,   163,    22,    23,    24,    83,    84,    85,    25,
      86,    63,    25,    66,    36,    37,    38,    57,    56,    57,
      58,    73,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    85,    48,     3,     4,     5,     3,     4,
       5,     9,    46,    26,     9,    28,    25,    26,   124,   101,
     126,   127,    25,    21,    22,    23,    24,    43,    44,    27,
      25,    45,    27,   139,    34,    35,    34,    35,     9,    34,
      35,    25,    26,   125,   150,    33,    27,   130,    29,    47,
     133,   161,    47,   123,   160,    29,    26,   163,    28,    26,
      26,    28,    28,   131,   132,   175,    26,    26,    28,    28,
      26,   154,    28,    25,    26,    25,    26,   147,    25,    26,
       9,   158,    75,    76,    81,    82,   169,   155,   156,   172,
     173,     3,     4,     5,    26,    33,     8,     9,    10,    30,
      12,    13,    14,    15,    25,    29,     9,    33,    20,    21,
      22,    23,    24,    25,    11,    27,    31,    57,    29,    31,
      32,   147,    34,    35,   125,    73,    63,     3,     4,     5,
      74,    -1,     8,     9,    10,    47,    12,    13,    14,    15,
      -1,    -1,    -1,    -1,    20,    21,    22,    23,    24,    25,
      -1,    27,    -1,    -1,    -1,    31,    32,    -1,    34,    35,
      -1,    -1,    -1,     3,     4,     5,    -1,    -1,     8,     9,
      10,    47,    12,    13,    14,    15,    -1,    -1,    -1,    -1,
      20,    21,    22,    23,    24,    25,    -1,    27,    -1,    -1,
      -1,    31,    32,    -1,    34,    35,    -1,    -1,    -1,     3,
       4,     5,    -1,    -1,     8,     9,    10,    47,    12,    13,
      14,    15,    -1,    -1,    -1,    -1,    20,    21,    22,    23,
      24,    25,    -1,    27,    -1,    -1,    -1,    31,    32,    -1,
      34,    35,    -1,    -1,    -1,     3,     4,     5,    -1,    -1,
       8,     9,    10,    47,    12,    13,    14,    15,    -1,    -1,
      -1,    -1,    20,    21,    22,    23,    24,    25,    -1,    27,
      -1,    -1,    -1,    31,    -1,    -1,    34,    35,     3,     4,
       5,     3,     4,     5,     9,    -1,    -1,     9,    -1,    47,
      -1,    -1,     3,     4,     5,    -1,    -1,    -1,     9,    -1,
      -1,    -1,    27,    -1,    -1,    27,    31,    32,    30,    34,
      35,    -1,    34,    35,    -1,    -1,    27,    28,    -1,    -1,
      -1,    -1,    47,    34,    35,    47,     3,     4,     5,     3,
       4,     5,     9,    -1,    -1,     9,    47,    -1,    -1,    -1,
       3,     4,     5,    -1,    -1,    -1,     9,    -1,    -1,    -1,
      27,    -1,    -1,    27,    31,    -1,    30,    34,    35,    -1,
      34,    35,    -1,    -1,    27,    -1,    -1,    -1,    -1,    -1,
      47,    34,    35,    47,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    47
>>>>>>> yacc二义性
  };

  const signed char
   YaccParser ::yystos_[] =
  {
       0,     3,     4,     5,     8,     9,    10,    12,    13,    14,
      15,    20,    21,    22,    23,    24,    25,    27,    31,    34,
      35,    47,    51,    52,    53,    54,    55,    56,    57,    58,
      60,    61,    62,    63,    64,    65,    72,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    87,    88,
      89,    90,    27,    29,    85,    86,    27,    27,    27,    25,
      25,    25,    74,    89,    74,    32,    52,     0,    48,    53,
      25,    25,    26,    46,    45,    43,    44,    39,    40,    41,
      42,    34,    35,    36,    37,    38,    33,     9,    68,    69,
      87,    82,    87,    28,    73,    75,    75,    85,    74,    56,
      74,    89,    74,    25,     9,    69,    28,    32,    75,    77,
      78,    79,    79,    80,    80,    80,    80,    81,    81,    82,
      82,    82,    75,    27,    29,    26,    33,    26,    28,    30,
      28,    25,    25,    28,    66,    67,    89,    30,    68,    31,
      70,    75,    75,    53,    74,    74,    53,    26,    28,     9,
<<<<<<< HEAD
      33,    86,    32,    70,    71,    11,    25,    25,    66,    31,
      59,    29,    86,    70,    33,    26,    32,    53,    74,    74,
      32,    52,    30,    70,    70,    28,    28,    32,    86,    53,
      53
=======
      33,    32,    70,    71,    11,    25,    25,    66,    31,    59,
      29,    86,    70,    26,    32,    53,    74,    74,    32,    52,
      30,    70,    28,    28,    32,    86,    53,    53
>>>>>>> yacc二义性
  };

  const signed char
   YaccParser ::yyr1_[] =
  {
<<<<<<< HEAD
       0,    50,    51,    52,    52,    53,    53,    53,    53,    53,
      53,    53,    53,    53,    53,    53,    53,    54,    55,    56,
      56,    57,    58,    58,    59,    59,    60,    61,    61,    62,
      62,    63,    64,    64,    65,    66,    66,    66,    66,    67,
      67,    67,    68,    68,    68,    68,    68,    68,    69,    69,
      70,    70,    70,    71,    71,    72,    73,    73,    74,    74,
      75,    75,    76,    76,    77,    77,    78,    78,    78,    79,
      79,    79,    79,    79,    80,    80,    80,    81,    81,    81,
      81,    82,    82,    83,    83,    83,    83,    84,    84,    85,
      86,    86,    87,    87,    88,    88,    88,    89,    89,    89,
      90,    90,    90
=======
       0,    50,    51,    51,    52,    52,    53,    53,    53,    53,
      53,    53,    53,    53,    53,    53,    53,    53,    54,    55,
      56,    56,    57,    58,    58,    59,    59,    60,    61,    61,
      62,    62,    63,    64,    64,    65,    66,    66,    66,    66,
      67,    67,    67,    68,    68,    68,    68,    69,    69,    70,
      70,    70,    71,    71,    72,    73,    73,    74,    74,    75,
      75,    76,    76,    77,    77,    78,    78,    78,    79,    79,
      79,    79,    79,    80,    80,    80,    81,    81,    81,    81,
      82,    82,    83,    83,    83,    83,    84,    84,    85,    86,
      86,    87,    87,    88,    88,    88,    89,    89,    89,    90,
      90,    90
>>>>>>> yacc二义性
  };

  const signed char
   YaccParser ::yyr2_[] =
  {
<<<<<<< HEAD
       0,     2,     2,     1,     2,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     2,     2,     2,
       3,     2,     2,     3,     2,     3,     6,     9,     9,     5,
       7,     5,     2,     3,     2,     2,     4,     3,     5,     0,
       1,     3,     1,     3,     3,     4,     5,     6,     1,     3,
       1,     2,     3,     1,     3,     3,     1,     3,     1,     3,
       1,     1,     1,     3,     1,     3,     1,     3,     3,     1,
       3,     3,     3,     3,     1,     3,     3,     1,     3,     3,
       3,     1,     2,     1,     1,     3,     1,     3,     4,     3,
       1,     2,     1,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1
=======
       0,     2,     1,     2,     1,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       2,     3,     2,     2,     3,     2,     3,     6,     9,     9,
       5,     7,     5,     2,     3,     2,     2,     4,     3,     5,
       0,     1,     3,     1,     3,     3,     5,     1,     3,     1,
       2,     3,     1,     3,     3,     1,     3,     1,     3,     1,
       1,     1,     3,     1,     3,     1,     3,     3,     1,     3,
       3,     3,     3,     1,     3,     3,     1,     3,     3,     3,
       1,     2,     1,     1,     3,     1,     3,     4,     3,     1,
       2,     1,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1
>>>>>>> yacc二义性
  };


#if YYDEBUG || 1
  // YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
  // First, the terminals, then, starting at \a YYNTOKENS, nonterminals.
  const char*
  const  YaccParser ::yytname_[] =
  {
  "\"end of file\"", "error", "\"invalid token\"", "INT_CONST",
  "LL_CONST", "FLOAT_CONST", "STR_CONST", "ERR_TOKEN", "SLASH_COMMENT",
  "IDENT", "IF", "ELSE", "FOR", "WHILE", "CONTINUE", "BREAK", "SWITCH",
  "CASE", "GOTO", "DO", "RETURN", "CONST", "INT", "FLOAT", "VOID",
  "SEMICOLON", "COMMA", "LPAREN", "RPAREN", "LBRACKET", "RBRACKET",
  "LBRACE", "RBRACE", "ASSIGN", "PLUS", "MINUS", "STAR", "SLASH",
  "PERCENT", "LT", "GT", "LE", "GE", "EQ", "NE", "LOGICAL_AND",
  "LOGICAL_OR", "NOT", "END", "THEN", "$accept", "PROGRAM", "STMT_LIST",
  "STMT", "CONTINUE_STMT", "EXPR_STMT", "VAR_DECLARATION", "VAR_DECL_STMT",
  "BLOCK_STMT", "FUNC_BODY", "FUNC_DECL_STMT", "FOR_STMT", "IF_STMT",
  "WHILE_STMT", "RETURN_STMT", "BREAK_STMT", "PARAM_DECLARATOR",
  "PARAM_DECLARATOR_LIST", "VAR_DECLARATOR", "VAR_DECLARATOR_LIST",
  "INITIALIZER", "INITIALIZER_LIST", "ASSIGN_EXPR", "EXPR_LIST", "EXPR",
  "NOCOMMA_EXPR", "LOGICAL_OR_EXPR", "LOGICAL_AND_EXPR", "EQUALITY_EXPR",
  "RELATIONAL_EXPR", "ADDSUB_EXPR", "MULDIV_EXPR", "UNARY_EXPR",
  "BASIC_EXPR", "FUNC_CALL_EXPR", "ARRAY_DIMENSION_EXPR",
  "ARRAY_DIMENSION_EXPR_LIST", "LEFT_VAL_EXPR", "LITERAL_EXPR", "TYPE",
  "UNARY_OP", YY_NULLPTR
  };
#endif


#if YYDEBUG
  const short
   YaccParser ::yyrline_[] =
  {
<<<<<<< HEAD
       0,   140,   140,   147,   151,   158,   161,   164,   167,   170,
     173,   176,   179,   182,   185,   188,   191,   198,   204,   210,
     213,   219,   225,   228,   234,   237,   243,   250,   254,   261,
     264,   270,   276,   279,   285,   294,   298,   304,   308,   318,
     321,   325,   332,   335,   338,   345,   352,   359,   369,   373,
     380,   383,   386,   392,   396,   403,   409,   413,   420,   423,
     438,   441,   447,   450,   456,   459,   465,   468,   471,   477,
     480,   483,   486,   489,   495,   498,   501,   507,   510,   513,
     516,   522,   525,   531,   534,   537,   540,   546,   561,   568,
     574,   578,   585,   589,   596,   599,   602,   608,   611,   614,
     620,   623,   626
=======
       0,   140,   140,   144,   150,   154,   161,   164,   167,   170,
     173,   176,   179,   182,   185,   188,   191,   194,   201,   207,
     213,   216,   222,   228,   231,   237,   240,   246,   253,   257,
     264,   267,   273,   279,   282,   288,   297,   301,   307,   311,
     321,   324,   328,   335,   338,   341,   348,   358,   362,   369,
     372,   375,   381,   385,   392,   398,   402,   409,   412,   427,
     430,   436,   439,   445,   448,   454,   457,   460,   466,   469,
     472,   475,   478,   484,   487,   490,   496,   499,   502,   505,
     511,   514,   520,   523,   526,   529,   535,   550,   557,   563,
     567,   574,   578,   585,   588,   591,   597,   600,   603,   609,
     612,   615
>>>>>>> yacc二义性
  };

  void
   YaccParser ::yy_stack_print_ () const
  {
    *yycdebug_ << "Stack now";
    for (stack_type::const_iterator
           i = yystack_.begin (),
           i_end = yystack_.end ();
         i != i_end; ++i)
      *yycdebug_ << ' ' << int (i->state);
    *yycdebug_ << '\n';
  }

  void
   YaccParser ::yy_reduce_print_ (int yyrule) const
  {
    int yylno = yyrline_[yyrule];
    int yynrhs = yyr2_[yyrule];
    // Print the symbols being reduced, and their result.
    *yycdebug_ << "Reducing stack by rule " << yyrule - 1
               << " (line " << yylno << "):\n";
    // The symbols being reduced.
    for (int yyi = 0; yyi < yynrhs; yyi++)
      YY_SYMBOL_PRINT ("   $" << yyi + 1 << " =",
                       yystack_[(yynrhs) - (yyi + 1)]);
  }
#endif // YYDEBUG


#line 4 "yacc.y"
} //  FE 
<<<<<<< HEAD
#line 2597 "yacc.tab.c"

#line 631 "yacc.y"
=======
#line 2564 "yacc.tab.c"

#line 621 "yacc.y"
>>>>>>> yacc二义性


void FE::YaccParser::error(const FE::location& location, const std::string& message)
{
    std::cerr << "msg: " << message << ", error happened at: " << location << std::endl;
}
