/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: parser.c
 * Autor: Bambura Filip xbambuf00
 */

#include "parser.h"
#include "error.h"
#include "expr_parser.h"
#include "scanner.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/** Size of the buffer for a syntax error message */
#define MESSAGE_MAX 256

/**
 * @brief State of the parser passed to every parsing function
 */
typedef struct {
    Token current; // Token the parser is looking at (one token lookahead)
} Parser;

/* ---------- Token helpers ---------- */

/*
 * AI pomoc: Pomocná funkcia pre prevod typu tokenu na textový reťazec v chybových správach.
 * Nástroj/Model: Gemini 3.8 Flash - Antigravity
 * Prompt: "Pozri si v dokumentacii gramatika.md terminaly a tokeny v scanner.h. Potrebujem aby si pridal
 * staticku funkciu ktora pre pre konkretny token vrati jeho verziu ako string - potom do budeme chcem pouzit
 * v chybovych spravach ked nastane syntax chyba. Pouzi vsetky tekeny zo scannera a pri neznamemom vrat
 * unknown token"
 */
/**
 * @brief Returns a readable name of a token type for error messages
 * @param type Token type to describe
 * @return Constant string with the token name
 */
static const char *token_name(TokenType type) {
    switch (type) {
    case TOKEN_EOF:
        return "end of file";
    case TOKEN_EOL:
        return "end of line";
    case TOKEN_BLOCK_BEG:
        return "start of block";
    case TOKEN_BLOCK_END:
        return "end of block";
    case TOKEN_IDENTIFIER:
        return "identifier";
    case TOKEN_INT_LIT:
        return "integer literal";
    case TOKEN_DOUBLE_LIT:
        return "double literal";
    case TOKEN_STRING_LIT:
        return "string literal";
    case TOKEN_KW_DEF:
        return "'def'";
    case TOKEN_KW_DO:
        return "'do'";
    case TOKEN_KW_DOUBLE:
        return "'Double'";
    case TOKEN_KW_ELSE:
        return "'else'";
    case TOKEN_KW_IF:
        return "'if'";
    case TOKEN_KW_IMPORT:
        return "'import'";
    case TOKEN_KW_INT:
        return "'Int'";
    case TOKEN_KW_RETURN:
        return "'return'";
    case TOKEN_KW_STRING:
        return "'String'";
    case TOKEN_KW_THEN:
        return "'then'";
    case TOKEN_KW_UNIT:
        return "'Unit'";
    case TOKEN_KW_VAL:
        return "'val'";
    case TOKEN_KW_VAR:
        return "'var'";
    case TOKEN_KW_WHILE:
        return "'while'";
    case TOKEN_KW_BOOL:
        return "'Boolean'";
    case TOKEN_KW_CASE:
        return "'case'";
    case TOKEN_KW_CLASS:
        return "'class'";
    case TOKEN_KW_EXTENS:
        return "'extension'";
    case TOKEN_KW_FOR:
        return "'for'";
    case TOKEN_KW_LIST:
        return "'List'";
    case TOKEN_KW_MATCH:
        return "'match'";
    case TOKEN_KW_TYPE:
        return "'type'";
    case TOKEN_PLUS:
        return "'+'";
    case TOKEN_MINUS:
        return "'-'";
    case TOKEN_MUL:
        return "'*'";
    case TOKEN_DIV:
        return "'/'";
    case TOKEN_ASSIGN:
        return "'='";
    case TOKEN_EQ:
        return "'=='";
    case TOKEN_NEQ:
        return "'!='";
    case TOKEN_LT:
        return "'<'";
    case TOKEN_LTE:
        return "'<='";
    case TOKEN_GT:
        return "'>'";
    case TOKEN_GTE:
        return "'>='";
    case TOKEN_LPAREN:
        return "'('";
    case TOKEN_RPAREN:
        return "')'";
    case TOKEN_COLON:
        return "':'";
    case TOKEN_COMMA:
        return "','";
    case TOKEN_SEMICOLON:
        return "';'";
    case TOKEN_DOT:
        return "'.'";
    case TOKEN_AT_MAIN:
        return "'@main'";
    }
    return "unknown token";
}

/**
 * @brief Reports a syntax error at the current token and terminates the compiler
 * @param p Parser state
 * @param what Description of what the grammar expects at this point
 */
static void syntax_error(const Parser *p, const char *what) {
    char message[MESSAGE_MAX];
    snprintf(message, sizeof(message), "line %d: expected %s, found %s", p->current.line, what,
             token_name(p->current.type));
    error_exit(ERR_SYNTAX, message);
}

/**
 * @brief Frees the current token and reads the next one from the scanner
 * @param p Parser state
 */
static void advance(Parser *p) {
    token_free(&p->current);
    int result = scanner_get_next_token(&p->current);
    if (result != ERR_OK) {
        error_exit(result, "Reading of the next token failed");
    }
}

/*
 * AI pomoc: Pomocné funkcie pre kontrolu a posun tokenov v rekurzívnom zostupe.
 * Nástroj/Model: Gemini 3.8 Flash - Antigravity
 * Prompt: "Dobre, Do parser.c som dopisal syntax_error na hlasenie chyb a advance.
 * Teraz potrebujem doplnit tri pomocne funkcie pre rekurzivny zostup: 1.
 * check(p, type) - len zisti ci aktualny token sedi s typom a vrati bool. 2. accept(p, type) - ak sedi typ,
 * zavola advance a vrati true, inak false. 3. expect(p, type) - ak accept neprejde, zavola syntax_error s
 * nazvom ocakavaneho tokenu cez token_name. Vsetko static."
 */
/**
 * @brief Checks the type of the current token without consuming it
 * @param p Parser state
 * @param type Expected token type
 * @return True if the current token has the given type
 */
static bool check(const Parser *p, TokenType type) { return p->current.type == type; }

/**
 * @brief Consumes the current token if it has the given type
 * @param p Parser state
 * @param type Expected token type
 * @return True if the token matched and was consumed
 */
static bool accept(Parser *p, TokenType type) {
    if (!check(p, type)) {
        return false;
    }
    advance(p);
    return true;
}

/**
 * @brief Consumes the current token, which must have the given type
 * @param p Parser state
 * @param type Required token type, a mismatch is a syntax error
 */
static void expect(Parser *p, TokenType type) {
    if (!accept(p, type)) {
        syntax_error(p, token_name(type));
    }
}

/*
 * AI pomoc: Pomocná funkcia na detekciu začiatku výrazu podľa množiny First(expr).
 * Nástroj/Model: Gemini 3.8 Flash - Antigravity
 * Prompt: "Pozri sa do doc/ll_gramatika.md kde je First(expr). Dopln do parser.c funkciu
 * starts_expression(TokenType type), ktora vrati true ak dany token moze zacnat vyraz - cize identifikator,
 * int/double/string literaly, lava zatvorka a unarne plus a minus. Ostatne false."
 */
/**
 * @brief Decides whether a token can start an expression, the set FIRST(<expr>)
 * @param type Token type to test
 * @return True if the token can be the first token of an expression
 */
static bool starts_expression(TokenType type) {
    switch (type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LIT:
    case TOKEN_DOUBLE_LIT:
    case TOKEN_STRING_LIT:
    case TOKEN_LPAREN:
    case TOKEN_MINUS:
    case TOKEN_PLUS:
        return true;
    default:
        return false;
    }
}

/* ---------- Grammar rules ---------- */

/*
 * AI pomoc: Parsovanie prologu programu podľa pravidla 2 LL gramatiky.
 * Nástroj/Model: Gemini 3.8 Flash - Antigravity
 * Prompt: "Pozri si pravidlo 2 v doc/ll_gramatika.md pre prolog programu. Napis funkciu parse_prolog, ktora
 * podla neho overi povinnu postupnost import ifj26.* a koniec riadku pomocou nasich funkcii expect a check.
 * nazov identifikatora musi byt 'ifj26', inak syntax error."
 */
/**
 * @brief Parses the mandatory prolog of the program (rule 2: <prolog> -> import id . * eol)
 * @param p Parser state
 */
static void parse_prolog(Parser *p) {
    expect(p, TOKEN_KW_IMPORT);
    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL ||
        strcmp(p->current.value.str_val, "ifj26") != 0) {
        syntax_error(p, "'ifj26'");
    }
    advance(p);
    expect(p, TOKEN_DOT);
    expect(p, TOKEN_MUL);
    expect(p, TOKEN_EOL);
}

/*
 * AI pomoc: Pomocná funkcia pre prevod tokenu dátového typu na hodnotu AstType.
 * Nástroj/Model: Claude Code
 * Prompt: "pozri do ast.h na enum AstType a do scanner.h na tokeny typov. dopis mi do parser.c
 * staticku funkciu parse_type(Parser *p), ktora cez switch skontroluje ci je aktualny token Int,
 * Double, String alebo Unit, zavola advance(p) a vrati prislusny AST_TYPE_*. ak tam pride iny token
 * tak zavolaj syntax_error s 'type'"
 */
/**
 * @brief Parses a data type keyword (rules 14-17: <type> -> Int | Double | String | Unit)
 * @param p Parser state
 * @return Parsed AstType value
 */
static AstType parse_type(Parser *p) {
    switch (p->current.type) {
    case TOKEN_KW_INT:
        advance(p);
        return AST_TYPE_INT;
    case TOKEN_KW_DOUBLE:
        advance(p);
        return AST_TYPE_DOUBLE;
    case TOKEN_KW_STRING:
        advance(p);
        return AST_TYPE_STRING;
    case TOKEN_KW_UNIT:
        advance(p);
        return AST_TYPE_UNIT;
    default:
        syntax_error(p, "type");
        return AST_TYPE_NONE;
    }
}

/**
 * @brief Parses a single formal parameter (rule 13: <param> -> id : <type>)
 * @param p Parser state
 * @return Newly allocated AstParam node
 */
static AstParam *parse_param(Parser *p) {
    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "parameter name");
    }
    AstParam *param = ast_param_new(p->current.value.str_val, AST_TYPE_NONE);
    advance(p);
    expect(p, TOKEN_COLON);
    param->type = parse_type(p);
    return param;
}

/**
 * @brief Parses a parameter list (rules 9-12: <params> -> <param> <params_next> | eps)
 * @param p Parser state
 * @return Head of the linked list of parameters, or NULL if empty
 */
static AstParam *parse_params(Parser *p) {
    if (!check(p, TOKEN_IDENTIFIER)) {
        return NULL; /* Rule 10: <params> -> eps */
    }
    AstParam *head = parse_param(p);
    AstParam *tail = head;

    /* Rules 11, 12: <params_next> -> , <param> <params_next> | eps */
    while (accept(p, TOKEN_COMMA)) {
        if (check(p, TOKEN_RPAREN)) {
            break;
        }
        tail->next = parse_param(p);
        tail = tail->next;
    }
    return head;
}

/**
 * @brief Parses an optional return type annotation (rules 18, 19: <ret_type> -> : <type> | eps)
 * @param p Parser state
 * @return Parsed return type, or AST_TYPE_NONE if omitted
 */
static AstType parse_ret_type(Parser *p) {
    if (accept(p, TOKEN_COLON)) {
        return parse_type(p);
    }
    return AST_TYPE_NONE;
}

/**
 * @brief Decides whether a token can start an expression at the beginning of a line
 * @param type Token type to test
 * @return True if the token can start a statement expression (unary + and - are forbidden)
 */
static bool starts_line_expression(TokenType type) {
    return starts_expression(type) && type != TOKEN_MINUS && type != TOKEN_PLUS;
}

/**
 * @brief Parses a single statement line in a block (rules 25, 29, 34: expression statement)
 * @param p Parser state
 * @return Newly allocated AstStmt node
 */
static AstStmt *parse_stmt_line(Parser *p) {
    if (!starts_line_expression(p->current.type)) {
        syntax_error(p, "statement");
    }
    int line = p->current.line;
    AstExpr *expr = parse_expression(&p->current);
    expect(p, TOKEN_EOL);

    AstStmt *stmt = ast_stmt_new(AST_STMT_EXPR, line);
    stmt->as.expr = expr;
    return stmt;
}

/**
 * @brief Parses an indented block of statements (rules 22-24: <block> -> indent <stmt_line> <stmt_lines>
 * dedent)
 * @param p Parser state
 * @return Head of the linked list of statements in the block
 */
static AstStmt *parse_block(Parser *p) {
    expect(p, TOKEN_BLOCK_BEG);

    AstStmt *head = parse_stmt_line(p);
    AstStmt *tail = head;

    /*
     * AI pomoc: Doplnenie cyklu pre zreťazenie príkazov vo viacriadkovom bloku.
     * Nástroj/Model: Claude Code
     * Prompt: "mam rozpisany parse_block v parser.c kde uz kontrolujem BLOCK_BEG a nacitam prvy
     * prikaz do head. dopln mi tam cyklus ktory bude volat parse_stmt_line kym nepride BLOCK_END
     * alebo EOF a pripajat prikazy na koniec zoznamu cez tail pointer, a na konci skontroluj BLOCK_END"
     */
    while (!check(p, TOKEN_BLOCK_END) && !check(p, TOKEN_EOF)) {
        tail->next = parse_stmt_line(p);
        while (tail->next != NULL) {
            tail = tail->next;
        }
    }

    expect(p, TOKEN_BLOCK_END);
    return head;
}

/**
 * @brief Parses a function body (rules 20, 21: <func_body> -> eol <block> | <expr> eol)
 * @param p Parser state
 * @return First statement of the function body (never NULL)
 */
static AstStmt *parse_func_body(Parser *p) {
    if (accept(p, TOKEN_EOL)) {
        return parse_block(p); /* Rule 20: <func_body> -> eol <block> */
    }
    if (!starts_expression(p->current.type)) {
        syntax_error(p, "function body");
    }
    /* Rule 21: <func_body> -> <expr> eol */
    int line = p->current.line;
    AstExpr *expr = parse_expression(&p->current);
    expect(p, TOKEN_EOL);

    AstStmt *stmt = ast_stmt_new(AST_STMT_EXPR, line);
    stmt->as.expr = expr;
    return stmt;
}

/**
 * @brief Parses a function definition (rules 5, 6: <def> -> [@main <opt_eol>] def id ( <params> ) <ret_type>
 * = <func_body>)
 * @param p Parser state
 * @return Newly allocated AstFunc node
 */
static AstFunc *parse_def(Parser *p) {
    bool is_main = false;
    if (accept(p, TOKEN_AT_MAIN)) {
        is_main = true;
        accept(p, TOKEN_EOL); /* Rules 7, 8: <opt_eol> -> eol | eps */
        expect(p, TOKEN_KW_DEF);
    } else if (!accept(p, TOKEN_KW_DEF)) {
        syntax_error(p, "'def' or '@main'");
    }

    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "function name");
    }
    AstFunc *func = ast_func_new(p->current.value.str_val, p->current.line);
    func->is_main = is_main;
    advance(p);

    expect(p, TOKEN_LPAREN);
    func->params = parse_params(p);
    expect(p, TOKEN_RPAREN);
    func->ret_type = parse_ret_type(p);
    expect(p, TOKEN_ASSIGN);
    func->body = parse_func_body(p);

    return func;
}

/**
 * @brief Parses all top-level definitions until EOF (rules 3, 4: <top_list> -> <def> <top_list> | eps)
 * @param p Parser state
 * @param program Target AST program node
 */
static void parse_top_list(Parser *p, AstProgram *program) {
    AstFunc *tail = NULL;
    while (!check(p, TOKEN_EOF)) {
        AstFunc *func = parse_def(p);
        if (tail == NULL) {
            program->functions = func;
        } else {
            tail->next = func;
        }
        tail = func;
    }
}

/* Rule 1: <program> -> <prolog> <top_list> */
AstProgram *parser_parse(void) {
    Parser p = {0};
    advance(&p);

    AstProgram *program = ast_program_new();
    parse_prolog(&p);
    parse_top_list(&p, program);
    expect(&p, TOKEN_EOF);

    return program;
}
