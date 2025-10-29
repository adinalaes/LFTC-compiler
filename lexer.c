#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "lexer.h"
#include "utils.h"

char ATOMS[][11] = {
	"ID",
	//keywords
	"TYPE_CHAR", "TYPE_DOUBLE","TYPE_INT", "ELSE","IF","RETURN","STRUCT","VOID","WHILE",
	//constants
	"INT","DOUBLE","CHAR","STRING",
	//delimiters
	"COMMA","SEMICOLON","LPAR","RPAR","LBRACKET","RBRACKET","LACC","RACC","END",
	//operators
	"ADD","SUB","MUL","DIV","DOT","AND","OR","NOT","ASSIGN","EQUAL","NOTEQ","LESS","LESSEQ","GREATER","GREATEREQ",
};

Token *tokens;	// single linked list of tokens
Token *lastTk;	// the last token in list

int line=1;		// the current line in the input file



char* tkCodeName(int code) {
	return ATOMS[code];
}

// adds a token to the end of the tokens list and returns it
// sets its code and line
Token *addTk(int code){
	Token *tk=safeAlloc(sizeof(Token));
	tk->code=code;
	tk->line=line;
	tk->next=NULL;
	if(lastTk){
		lastTk->next=tk;
		}else{
		tokens=tk;
		}
	lastTk=tk;
	return tk;
	}

char* extract(const char* begin, const char* end) {
	int length = (int)(end - begin + 1);
	char* sir = safeAlloc(length * sizeof(char));
	memcpy(sir, begin, (size_t)length - 1);
	sir[length - 1] = '\0';
	//printf("%d %s\n",length,sir);
	return sir;
}


Token* tokenize(const char* pch) {
	const char* start/*, * i, * j*/;
	Token* tk;
	for (;;) {

		//printf("#%c(%d)\n", *pch, *pch);

		switch (*pch) {

		case ' ':case '\t':pch++; break;
		case '\r':		// handles different kinds of newlines (Windows: \r\n, Linux: \n, MacOS, OS X: \r or \n)
			if (pch[1] == '\n')pch++;
			// fallthrough to \n
		case '\n':
			line++;
			pch++;
			break;

			// delimiters
		case '\0':addTk(END); return tokens;
		case ',':addTk(COMMA); pch++; break;
		case ';':addTk(SEMICOLON); pch++; break;
		case '(':addTk(LPAR); pch++; break;
		case ')':addTk(RPAR); pch++; break;
		case '[':addTk(LBRACKET); pch++; break;
		case ']':addTk(RBRACKET); pch++; break;
		case '{':addTk(LACC); pch++; break;
		case '}':addTk(RACC); pch++; break;

			// operators
		case '+':addTk(ADD); pch++; break;
		case '-':addTk(SUB); pch++; break;
		case '*':addTk(MUL); pch++; break;
		case '/':
			if (pch[1] == '/') {
				for (start = pch++; *pch != '\n' && *pch != '\r' && *pch != '\0'; pch++) {}
			}
			else {
				addTk(DIV);
				pch++;
			}
			break;
		case '.':addTk(DOT); pch++; break;
		case '&':
			if (pch[1] == '&') {
				addTk(AND);
				pch += 2;
			}
			else {
				err("invalid char: %c (%d)", *pch, *pch);
			}
			break;
		case '|':
			if (pch[1] == '|') {
				addTk(OR);
				pch += 2;
			}
			else {
				err("invalid char: %c (%d)", *pch, *pch);
			}
			break;
		case '!':
			if (pch[1] == '=') {
				addTk(NOTEQ);
				pch += 2;
			}
			else {
				addTk(NOT);
				pch++;
			}
			break;
		case '=':
			if (pch[1] == '=') {
				addTk(EQUAL);
				pch += 2;
			}
			else {
				addTk(ASSIGN);
				pch++;
			}
			break;
		case '<':
			if (pch[1] == '=') {
				addTk(LESSEQ);
				pch += 2;
			}
			else {
				addTk(LESS);
				pch++;
			}
			break;
		case '>':
			if (pch[1] == '=') {
				addTk(GREATEREQ);
				pch += 2;
			}
			else {
				addTk(GREATER);
				pch++;
			}
			break;
		case '"': //string-uri
			pch++;
			start = pch;
			while (*pch != '"')
				pch++;
			char* text = extract(start, pch);
			tk = addTk(STRING);
			tk->text = text;
			pch++;
			break;
		case '\'': //char-uri
			if (pch[1] != '\'' && pch[2] == '\'') {
				tk = addTk(CHAR);
				tk->c = pch[1];
				pch = pch + 3;
			}
			else {
				err("invalid char: %c (%d)", *pch, *pch);
			}
			break;

			// keywords
		default:
			if (isalpha(*pch) || *pch == '_') {
				for (start = pch++; isalnum(*pch) || *pch == '_'; pch++) {}
				char* text = extract(start, pch);
				if (strcmp(text, "char") == 0)addTk(TYPE_CHAR);
				else
					if (strcmp(text, "double") == 0)addTk(TYPE_DOUBLE);
					else
						if (strcmp(text, "int") == 0)addTk(TYPE_INT);
						else
							if (strcmp(text, "else") == 0)addTk(ELSE);
							else
								if (strcmp(text, "if") == 0)addTk(IF);
								else
									if (strcmp(text, "return") == 0)addTk(RETURN);
									else
										if (strcmp(text, "struct") == 0)addTk(STRUCT);
										else
											if (strcmp(text, "void") == 0)addTk(VOID);
											else
												if (strcmp(text, "while") == 0)addTk(WHILE);
												else {
													tk = addTk(ID);
													tk->text = text;
												}
			}
			// numere int & double
			else if (isdigit(*pch)) {

				for (start = pch++; isdigit(*pch); pch++) {}

				//cazul double: [0-9]+ ( '.' [0-9]+ ( [eE] [+-]? [0-9]+ )? )
				if (*pch == '.'){
					pch++;
					for (start = pch++; isdigit(*pch); pch++) {}

					if (*pch == 'e' || *pch == 'E') {
						pch++;
						if (*pch == '+' || *pch == '-') {
							pch++;
						}
						for (start = pch++; isdigit(*pch); pch++) {}
					}
					char* text = extract(start, pch);
					tk = addTk(DOUBLE);
					tk->d = atof(text);
				}

				//cazul double: [0-9]+  ( '.' [0-9]+ )? [eE] [+-]? [0-9]+ )
				else if(*pch == 'e' || *pch == 'E') {
					pch++;
					if (*pch == '+' || *pch == '-') {
						pch++;
					}
					for (start = pch++; isdigit(*pch); pch++) {}
					char* text = extract(start, pch);
					tk = addTk(DOUBLE);
					tk->d = atof(text);
				}

				//cazul int:  [0-9]+
				else {
					char* text = extract(start, pch);
					tk = addTk(INT);
					tk->i = atoi(text);
				}
			}
			else err("invalid char: %c (%d)", *pch, *pch);
		}
	}
}

char* getAtomEnum(int code) {
	return ATOMS[code];
}

void showTokens(const Token *tokens){
	for(const Token *tk=tokens;tk;tk=tk->next){
		char* aux = getAtomEnum(tk->code);

		printf("%d	%s",tk->line, aux);

		if (!strcmp(aux, "ID") || !strcmp(aux, "STRING")) printf(":%s\n", tk->text);
        else if (!strcmp(aux, "INT")) printf(":%d\n", tk->i);
        else if (!strcmp(aux, "CHAR")) printf(":%c\n", tk->c);
        else if (!strcmp(aux, "DOUBLE")) printf(":%g\n", tk->d);
        else printf("\n");
	}
}
