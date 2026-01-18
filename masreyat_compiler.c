// masreyat_compiler_franco_v2.c
// Compiler for Masreyat (Franco Egyptian) language
// Improved error handling with line/column tracking
// Compile: gcc masreyat_compiler_franco_v2.c -o msc -Wall -std=c11
// Usage: ./msc input.masr > output.c ; gcc output.c -o prog ; ./prog

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKEN_LEN 128
#define MAX_LINE_LEN 1024

typedef enum {
    TOK_EOF, TOK_IDENT, TOK_NUMBER, TOK_STRING,
    TOK_KEDA, TOK_LAW, TOK_WLA, TOK_KRR, TOK_MN, TOK_L, TOK_TALMA, TOK_KOL, TOK_FI,
    TOK_QOL, TOK_AS2L, TOK_RGG,
    TOK_PLUS, TOK_MINUS, TOK_MUL, TOK_DIV, TOK_ASSIGN,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_GT, TOK_LT, TOK_GTE, TOK_LTE, TOK_EQ
} TokenType;

typedef struct {
    TokenType type;
    char value[MAX_TOKEN_LEN];
    int line;
    int column;
} Token;

static char *input = NULL;
static int pos = 0;
static Token current_token;
static int current_line = 1;
static int current_column = 1;

// Forward declarations
void next_token(void);
void eat(TokenType t, const char *expected);
void error(const char *msg, const char *details);

void parse_statement(void);
void parse_expression(void);
void parse_block(void);

// Lexer with line/column tracking
static const char *keywords[] = {
    "keda", "law", "wla", "krr", "mn", "l", "talma", "kol", "fi",
    "qol", "as2l", "rgg", NULL
};

static TokenType keyword_types[] = {
    TOK_KEDA, TOK_LAW, TOK_WLA, TOK_KRR, TOK_MN, TOK_L, TOK_TALMA, TOK_KOL, TOK_FI,
    TOK_QOL, TOK_AS2L, TOK_RGG
};

void update_position(char c) {
    current_column++;
    if (c == '\n') {
        current_line++;
        current_column = 1;
    }
}

void skip_whitespace(void) {
    while (input[pos]) {
        if (input[pos] == '/' && input[pos+1] == '/') {
            // single line comment
            while (input[pos] && input[pos] != '\n') pos++;
            update_position('\n'); // للحساب
            pos++; // skip \n
            continue;
        }
        if (input[pos] == '/' && input[pos+1] == '*') {
            // multi-line comment (بسيط)
            pos += 2;
            while (input[pos] && !(input[pos] == '*' && input[pos+1] == '/')) {
                update_position(input[pos]);
                pos++;
            }
            if (input[pos]) pos += 2;
            continue;
        }
        if (isspace(input[pos])) {
            update_position(input[pos]);
            pos++;
            continue;
        }
        break;
    }
}

void read_number(void) {
    int i = 0;
    while (isdigit(input[pos]) || input[pos] == '.') {
        if (i < MAX_TOKEN_LEN - 1) current_token.value[i++] = input[pos];
        update_position(input[pos]);
        pos++;
    }
    current_token.value[i] = '\0';
    current_token.type = TOK_NUMBER;
}

void read_string(void) {
    int i = 0;
    update_position(input[pos]); // skip "
    pos++;
    while (input[pos] && input[pos] != '"') {
        if (i < MAX_TOKEN_LEN - 1) current_token.value[i++] = input[pos];
        update_position(input[pos]);
        pos++;
    }
    if (input[pos] == '"') {
        update_position(input[pos]);
        pos++;
    }
    current_token.value[i] = '\0';
    current_token.type = TOK_STRING;
}

void read_identifier(void) {
    int i = 0;
    while (isalnum(input[pos]) || input[pos] == '_') {
        if (i < MAX_TOKEN_LEN - 1) current_token.value[i++] = input[pos];
        update_position(input[pos]);
        pos++;
    }
    current_token.value[i] = '\0';

    // Check if keyword
    for (int k = 0; keywords[k]; k++) {
        if (strcmp(current_token.value, keywords[k]) == 0) {
            current_token.type = keyword_types[k];
            return;
        }
    }
    current_token.type = TOK_IDENT;
}

void next_token(void) {
    skip_whitespace();

    current_token.line = current_line;
    current_token.column = current_column;

    if (!input[pos]) {
        current_token.type = TOK_EOF;
        return;
    }

    char c = input[pos];

    if (isdigit(c) || (c == '.' && isdigit(input[pos + 1]))) {
        read_number();
        return;
    }

    if (c == '"') {
        read_string();
        return;
    }

    if (isalpha(c) || c == '_') {
        read_identifier();
        return;
    }

    // Operators & punctuation
    if (c == '+' ) { current_token.type = TOK_PLUS;   strcpy(current_token.value, "+");   update_position(c); pos++; return; }
    if (c == '-' ) { current_token.type = TOK_MINUS;  strcpy(current_token.value, "-");   update_position(c); pos++; return; }
    if (c == '*' ) { current_token.type = TOK_MUL;    strcpy(current_token.value, "*");   update_position(c); pos++; return; }
    if (c == '/' ) { current_token.type = TOK_DIV;    strcpy(current_token.value, "/");   update_position(c); pos++; return; }
    if (c == '(' ) { current_token.type = TOK_LPAREN; strcpy(current_token.value, "(");   update_position(c); pos++; return; }
    if (c == ')' ) { current_token.type = TOK_RPAREN; strcpy(current_token.value, ")");   update_position(c); pos++; return; }
    if (c == '{' ) { current_token.type = TOK_LBRACE; strcpy(current_token.value, "{");   update_position(c); pos++; return; }
    if (c == '}' ) { current_token.type = TOK_RBRACE; strcpy(current_token.value, "}");   update_position(c); pos++; return; }
    if (strncmp(&input[pos], "==", 2) == 0) { current_token.type = TOK_EQ;     strcpy(current_token.value, "==");  update_position(c); update_position(input[pos+1]); pos += 2; return; }
    if (strncmp(&input[pos], ">=", 2) == 0) { current_token.type = TOK_GTE;    strcpy(current_token.value, ">=");  update_position(c); update_position(input[pos+1]); pos += 2; return; }
    if (strncmp(&input[pos], "<=", 2) == 0) { current_token.type = TOK_LTE;    strcpy(current_token.value, "<=");  update_position(c); update_position(input[pos+1]); pos += 2; return; }
    if (c == '>' ) { current_token.type = TOK_GT;     strcpy(current_token.value, ">");   update_position(c); pos++; return; }
    if (c == '<' ) { current_token.type = TOK_LT;     strcpy(current_token.value, "<");   update_position(c); pos++; return; }
    if (c == '=' ) { current_token.type = TOK_ASSIGN; strcpy(current_token.value, "=");   update_position(c); pos++; return; }

    error("حرف غير متوقع", NULL);
}

// Error handling with line/column and token info
void error(const char *msg, const char *details) {
    fprintf(stderr, "\nخطأ في السطر %d، العمود %d:\n", current_token.line, current_token.column);
    fprintf(stderr, "  → %s\n", msg);
    if (details) {
        fprintf(stderr, "  تفاصيل: %s\n", details);
    }
    fprintf(stderr, "  التعبير المشكوك فيه: %s (نوع: %d)\n", current_token.value, current_token.type);
    exit(1);
}

void eat(TokenType t, const char *expected) {
    if (current_token.type == t) {
        next_token();
    } else {
        char buf[256];
        snprintf(buf, sizeof(buf), "توقعت %s لكن لقيت %s", expected, current_token.value);
        error(buf, NULL);
    }
}

// Parser functions with better error handling
void parse_expression(void) {
    if (current_token.type == TOK_NUMBER || current_token.type == TOK_STRING || current_token.type == TOK_IDENT) {
        printf("%s", current_token.value);
        next_token();
    } else if (current_token.type == TOK_LPAREN) {
        printf("(");
        next_token();
        parse_expression();
        eat(TOK_RPAREN, ")");
        printf(")");
    } else {
        error("تعبير غير متوقع", "رقم أو نص أو متغير أو (");
    }

    // Simple operators (no full precedence)
    while (current_token.type == TOK_PLUS || current_token.type == TOK_MINUS ||
           current_token.type == TOK_MUL || current_token.type == TOK_DIV) {
        printf(" %s ", current_token.value);
        next_token();
        parse_expression();
    }
}

void parse_assign(void) {
    eat(TOK_KEDA, "keda");
    if (current_token.type != TOK_IDENT) error("توقعت اسم متغير بعد keda", NULL);
    printf("int %s = ", current_token.value); // Assume int for simplicity
    next_token();
    eat(TOK_ASSIGN, "=");
    parse_expression();
    printf(";\n");
}

void parse_print(void) {
    eat(TOK_QOL, "qol");
    printf("printf(\"%%s\\n\", ");
    if (current_token.type == TOK_STRING) {
        printf("\"%s\"", current_token.value);
        next_token();
    } else {
        parse_expression();
    }
    printf(");\n");
}

void parse_if(void) {
    eat(TOK_LAW, "law");
    printf("if (");
    parse_expression();
    printf(") {\n");
    parse_block();
    printf("}\n");

    if (current_token.type == TOK_WLA) {
        eat(TOK_WLA, "wla");
        printf("else {\n");
        parse_block();
        printf("}\n");
    }
}

void parse_block(void) {
    eat(TOK_LBRACE, "{");
    while (current_token.type != TOK_RBRACE && current_token.type != TOK_EOF) {
        parse_statement();
    }
    eat(TOK_RBRACE, "}");
}

void parse_statement(void) {
    switch (current_token.type) {
        case TOK_KEDA: parse_assign(); break;
        case TOK_QOL: parse_print(); break;
        case TOK_LAW: parse_if(); break;
        default: error("جملة غير متوقعة", "keda أو qol أو law");
    }
}

void parse_program(void) {
    next_token();
    while (current_token.type != TOK_EOF) {
        parse_statement();
    }
}

// Main
int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "استخدام: %s ملف.masr\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "r");
    if (!f) { perror("فتح الملف"); return 1; }

    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);

    input = malloc(sz + 2);
    if (!input) { perror("ذاكرة"); return 1; }

    fread(input, 1, sz, f);
    input[sz] = '\n'; input[sz + 1] = '\0';
    fclose(f);

    printf("#include <stdio.h>\nint main(void) {\n");
    parse_program();
    printf("  return 0;\n}\n");

    free(input);
    return 0;
}