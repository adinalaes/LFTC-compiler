#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
#include "lexer.h"
#include "parser.h"

bool structDef();
bool fnDef();
bool varDef();
bool typeBase();
bool arrayDecl();
bool fnParam();
bool stmCompound();
bool expr();
bool exprAssign();
bool exprUnary();
bool exprOr();
bool exprAnd();
bool exprRel();
bool exprEq();
bool exprMul();
bool exprAdd();
bool exprCast();
bool exprPostfix();
bool exprPrimary();

Token *iTk;		// the iterator in the tokens list
Token *consumedTk;		// the last consumed token

void tkerr(const char *fmt,...){
	fprintf(stderr,"error in line %d: ",iTk->line);
	va_list va;
	va_start(va,fmt);
	vfprintf(stderr,fmt,va);
	va_end(va);
	fprintf(stderr,"\n");
	exit(EXIT_FAILURE);
	}

char* tkCodeName(int code);

bool consume(int code){
	//printf("%d: consume(%s)",iTk->line, tkCodeName(code));
	if(iTk->code==code){
		consumedTk=iTk;
		//printf(" => consumed\n");
		iTk=iTk->next;
		return true;
	}
	//printf(" => found %s\n", tkCodeName(iTk->code));
	return false;
}

// unit: ( structDef | fnDef | varDef )* END
bool unit() {
	printf("unit\n");
	for (;;) {
		if (structDef()) {}
		else if (fnDef()) {}
		else if (varDef()) {}
		else break;
	}
	if (consume(END)) {
		return true;
	}
	return false;
}


//structDef: STRUCT ID LACC varDef* RACC SEMICOLON
bool structDef() {
	printf("structDef\n");
	Token* start = iTk;
	if (consume(STRUCT)) {
		if (consume(ID)) {
			//Token* tkName = consumedTk;    //ID[tkName]
			if (consume(LACC)) {
				/*Symbol* s = findSymbolInDomain(symTable, tkName->text);
				if (s)tkerr("symbol redefinition: %s", tkName->text);
				s = addSymbolToDomain(symTable, newSymbol(tkName->text, SK_STRUCT));
				s->type.tb = TB_STRUCT;
				s->type.s = s;
				s->type.n = -1;
				pushDomain();
				owner = s;*/
				for (;;) {			//while(varDef()){}
					if (varDef()) {}
					else break;
				}
				if (consume(RACC)) {
					if (consume(SEMICOLON)) {
						/*owner = NULL; //owner e o variabila de tip symbol pointer
						dropDomain();*/
						return true;
					}
					else tkerr("Lipseste ; dupa definitia structrii.");
				}
				else tkerr("Lipseste } in definitia structurii.");
			}
		}
		else tkerr("Lipseste numele structurii.");
	}
	iTk = start;
	return false;
}

//varDef: typeBase ID arrayDecl? SEMICOLON
bool varDef() {
	printf("varDef\n");
	Token* start = iTk;
	if (typeBase()) {
		if (consume(ID)) {
			if (arrayDecl()) {}
			if (consume(SEMICOLON)) {
				return true;
			}
			else tkerr("Lipseste ; la sfarsit.");
		}
	}
	iTk = start;
	return false;
}

// typeBase: TYPE_INT | TYPE_DOUBLE | TYPE_CHAR | STRUCT ID
bool typeBase(/*Type* t*/) {
	printf("typeBase\n");
	//Token* start = iTk;
	if (consume(TYPE_INT)) {
		//t->tb = TB_INT;
		return true;
	}
	if (consume(TYPE_DOUBLE)) {
		return true;
	}
	if (consume(TYPE_CHAR)) {
		return true;
	}
	if (consume(STRUCT)) {
		if (consume(ID)) {
			return true;
		}
		else tkerr("Lipseste numele structurii.");
	}
	//iTk = start;
	return false;
}

//arrayDecl: LBRACKET INT? RBRACKET
bool arrayDecl() {
	printf("arrayDecl\n");
	Token* start = iTk;
	if (consume(LBRACKET)) {
		if (consume(INT)) {}
		if (consume(RBRACKET)) {
				return true;
		}
		else tkerr("Lipseste ] în declararea vectorului.");
	}
	iTk = start;
	return false;
}

/*
fnDef: (typeBase | VOID) ID
				LPAR(fnParam(COMMA fnParam)*) ? RPAR
				stmCompound
*/
bool fnDef() {
	printf("fnDef\n");
	Token* start = iTk;
	if (typeBase() || consume(VOID)) {
		if (consume(ID)) {
			if (consume(LPAR)) {
				if (fnParam()) {
					for (;;) {
						if (consume(COMMA)) {
							if (fnParam()) {}
							else {
								tkerr("Lipseste parametrul functiei de dupa virgula.");
								break;
							}
						}
						else {
							if (fnParam()) {
								tkerr("Lipseste , intre parametrii functiei.");
								break;
							}
							else {
								break;
							}
						}
					}
				}
				if (consume(RPAR)) {
					if (stmCompound()) {
						return true;
					}
					else tkerr("Lipseste continutul functiei.");
				}
				else tkerr("Expresie invalida sau lipseste ) in definitia functiei.");
			}
		}
		else tkerr("Lipseste numele functiei.");
	}
	iTk = start;
	return false;
}


//fnParam: typeBase ID arrayDecl?
bool fnParam() {
	printf("fnParam\n");
	Token* start = iTk; // se salveaza pozitia initiala a iteratorului
	if (typeBase()) {
		if (consume(ID)) {
			if (arrayDecl()) {}
			return true;
		}
		else tkerr("Lipseste numele parametrului.");
	}
	iTk = start;
	return false;
}



/*
stm: stmCompound
		| IF LPAR expr RPAR stm(ELSE stm) ?
		| WHILE LPAR expr RPAR stm
		| RETURN expr ? SEMICOLON
		| expr ? SEMICOLON
*/
bool stm() {
	printf("stm\n");
	Token* start = iTk;
	if (stmCompound()) {
		return true;
	}
	else if (consume(IF)) {
			if (consume(LPAR)) {
				if (expr()) {
					if (consume(RPAR)) {
						if (stm()) {
							if (consume(ELSE)) {
								if (stm()) {}
								else tkerr("Continut invalid dupa else.");
							}
							return true;
						}
						else tkerr("Continut invalid pentru if.");
					}
					else tkerr("Lipseste ) dupa conditia if-ului.");
				}
				else tkerr("Lipseste conditia if-ului.");
			}
			else tkerr("Lipseste ( dupa if.");
	}

	else if (consume(WHILE)) {
			if (consume(LPAR)) {
				if (expr()) {
					if (consume(RPAR)) {
						if (stm()) {
							return true;
						}
						else tkerr("Continut invalid pentru while.");
					}
					else tkerr("Lipseste ) dupa conditia pentru while.");
				}
				else tkerr("Lipseste conditia while-ului.");
			}
			else tkerr("Lipseste ( dupa while.");
	}

	else if (consume(RETURN)) {
			if (expr()) {}
			if (consume(SEMICOLON)) {
				return true;
			}
			else tkerr("Lipseste ; dupa return.");
	}

	else if (expr()) {
			if (consume(SEMICOLON)) {
				return true;
			}
			else tkerr("Expresie invalida sau lipseste ; .");
	}

	else if (consume(SEMICOLON)) {
		return true;
	}

	iTk = start;
	return false;
}

//stmCompound: LACC ( varDef | stm )* RACC
bool stmCompound() {
	printf("stmCompound\n");
	Token* start = iTk;
	if (consume(LACC)) {
        for (;;) {
            if (varDef()) {}
			else if (stm()) {}
				 else {
					break;
				 }
        }
		if (consume(RACC)) {
			return true;
		}
		else tkerr("Lipseste } la final.");
	}
	iTk = start;
	return false;
}

//expr: exprAssign
bool expr() {
	printf("expr\n");
	Token* start = iTk;
	if (exprAssign()) {
		return true;
	}
	iTk = start;
	return false;
}


//exprAssign: exprUnary ASSIGN exprAssign | exprOr
bool exprAssign() {
	printf("exprAssign\n");
	Token* start = iTk;
	if (exprUnary()) {
		if (consume(ASSIGN)) {
			if (exprAssign()) {
				return true;
			}
			else tkerr("Lipseste expresie dupa = .");
		}
	}
		iTk = start;

	if (exprOr()) {
		return true;
	}
	iTk = start;
	return false;
}



// exprOr: exprOr OR exprAnd | exprAnd
// A: A α1 | … | A αm | β1 | … | βn
// A = exprOr
// α1 = OR exprAnd
// β1 = exprAnd


// A: β1 A’ | … | βn A’
// exprOr: exprAnd exprOrPrim
//
// A’: α1 A’ | … | αm A’ | ε
// exprOrPrim: OR exprAnd exprOrPrim | ε   sau    exprOrPrim: (OR exprAnd exprOrPrim)?

bool exprOrPrim() {
	printf("exprOrPrim\n");
	Token* start = iTk;
	if (consume(OR)) {
		if (exprAnd()) {
			if (exprOrPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa || .");
	}
	iTk = start;
	return true; // ε
}

bool exprOr() {
	printf("exprOr\n");
	Token* start = iTk;
	if (exprAnd()) {
		if (exprOrPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}


// exprAnd: exprAnd AND exprEq | exprEq
// exprAnd: exprEq exprAndPrim
// exprAndPrim: AND exprEq exprAndPrim

bool exprAndPrim() {
	printf("exprAndPrim\n");
	Token* start = iTk;
	if (consume(AND)) {
		if (exprEq()) {
			if (exprAndPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa && .");
	}
	iTk = start;
	return true; // ε
}


bool exprAnd() {
	printf("exprAnd\n");
	Token* start = iTk;
	if (exprEq()) {
		if (exprAndPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}


// exprEq: exprEq ( EQUAL | NOTEQ ) exprRel | exprRel
// exprEq: exprRel exprEqPrim
// exprEqPrim: ( EQUAL | NOTEQ ) exprRel exprEqPrim

bool exprEqPrim() {
	printf("exprEqPrim\n");
	Token* start = iTk;
	if (consume(EQUAL) || consume(NOTEQ)) {
		if (exprRel()) {
			if (exprEqPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa = .");
	}
	iTk = start;
	return true; // ε
}


bool exprEq() {
	printf("exprEq\n");
	Token* start = iTk;
	if (exprRel()) {
		if (exprEqPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}


// exprRel: exprRel ( LESS | LESSEQ | GREATER | GREATEREQ ) exprAdd | exprAdd
// exprRel: exprAdd exprRelPrim
// exprRelPrim: ( LESS | LESSEQ | GREATER | GREATEREQ ) exprAdd exprRelPrim

bool exprRelPrim() {
	printf("exprRelPrim\n");
	Token* start = iTk;
	if (consume(LESS)) {
		if (exprAdd()) {
			if (exprRelPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa <.");
	}
	else if (consume(LESSEQ)) {
		if (exprAdd()) {
			if (exprRelPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa <=.");
	}
	else if (consume(GREATER)) {
		if (exprAdd()) {
			if (exprRelPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa >.");
	}
	else if (consume(GREATEREQ)) {
		if (exprAdd()) {
			if (exprRelPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa >=.");
	}
	iTk = start;
	return true; // ε
}


bool exprRel() {
	printf("exprRel\n");
	Token* start = iTk;
	if (exprAdd()) {
		if (exprRelPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}



// exprAdd: exprAdd ( ADD | SUB ) exprMul | exprMul
// exprAdd: exprMul exprAddPrim
// exprAddPrim: ( ADD | SUB ) exprMul exprAddPrim

bool exprAddPrim() {
	printf("exprAddPrim\n");
	Token* start = iTk;
	if (consume(ADD) || consume(SUB)) {
		if (exprMul()) {
			if (exprAddPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa operatorul aritmetic.");
	}
	iTk = start;
	return true; // ε
}


bool exprAdd() {
	printf("exprAdd\n");
	Token* start = iTk;
	if (exprMul()) {
		if (exprAddPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}

// exprMul: exprMul ( MUL | DIV ) exprCast | exprCast
// exprMul: exprCast exprMulPrim
// exprMulPrim: ( MUL | DIV ) exprCast exprMulPrim

bool exprMulPrim() {
	printf("exprMulPrim\n");
	Token* start = iTk;
	if (consume(MUL) || consume(DIV)) {
		if (exprCast()) {
			if (exprMulPrim()) {
				return true;
			}
		}
		else tkerr("Lipseste expresia dupa operatorul aritmetic.");
	}
	iTk = start;
	return true; // ε
}


bool exprMul() {
	printf("exprMul\n");
	Token* start = iTk;
	if (exprCast()) {
		if (exprMulPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}


// exprCast: LPAR typeBase arrayDecl? RPAR exprCast | exprUnary
bool exprCast() {
	printf("exprMul\n");
	Token* start = iTk;
	if (consume(LPAR)) {
		if (typeBase()) {
			if (arrayDecl()) {}
			if (consume(RPAR)) {
				if (exprCast()) {
					return true;
				}
			}
			else tkerr("Lipseste ) la finalul expresiei pentru cast.");
		}
		iTk = start;
	}
	if (exprUnary()) {
		return true;
	}
	iTk = start;
	return false;
}


// exprUnary: (SUB | NOT) exprUnary | exprPostfix
// exprUnary: ( SUB exprUnary | NOT exprPostfix ) exprPostfix
bool exprUnary() {
	printf("exprUnary\n");
	Token* start = iTk;
	if (consume(SUB)) {
		if (exprUnary()) {
			return true;
		}
		else tkerr("Expresia este invalida sau lipseste dupa -.");
	}

	if (consume(NOT)) {
		if (exprUnary()) {
			return true;
		}
		else tkerr("Lipseste expresia dupa !.");
	}

	iTk = start;
	if (exprPostfix()) {
		return true;
	}

	iTk = start;
	return false;
}


/*
exprPostfix: exprPostfix LBRACKET expr RBRACKET
| exprPostfix DOT ID
| exprPrimary

exprPostfix: exprPostfix ( LBRACKET expr RBRACKET | DOT ID ) | exprPrimary
*/

// exprPostfix: exprPrimary exprPostfixPrim
// exprPostfixPrim: ( LBRACKET expr RBRACKET | DOT ID ) exprPostfixPrim
bool exprPostfixPrim() {
	printf("exprPostfixPrim\n");
	Token* start = iTk;
	if (consume(LBRACKET)) {
		if (expr()) {
			if (consume(RBRACKET)) {
				if (exprPostfixPrim()) {
					return true;
				}
			}
			else tkerr("Expresie invalida sau lipseste ] la final.");
		}
	}

	if (consume(DOT)) {
		if (consume(ID)) {
			if (exprPostfixPrim()) {
				return true;
			}
			else tkerr("Expresie invalida sau lipseste . (DOT).");
		}
	}
	iTk = start;
	return true;
}


bool exprPostfix() {
	printf("exprPostfix\n");
	Token* start = iTk;
	if (exprPrimary()) {
		if (exprPostfixPrim()) {
			return true;
		}
	}
	iTk = start;
	return false;
}


/*
exprPrimary: ID ( LPAR ( expr(COMMA expr )* )? RPAR)?
| INT | DOUBLE | CHAR | STRING | LPAR expr RPAR
*/
bool exprPrimary() {
	printf("exprPrimary\n");
	Token* start = iTk;
	if (consume(ID)) {
		if (consume(LPAR)) {
			if (expr()) {
				for (;;) {
					if (consume(COMMA)) {
						if (expr()) {}
						else tkerr("Lipseste expresie dupa virgula");
					}
					else break;
				}
			}
			if (consume(RPAR)) {
				return true;
			}
			else tkerr("Expresie invalida sau lipseste ) .");
		}
		return true;
	}
	if (consume(INT)) {
		return true;
	}
	if (consume(DOUBLE)) {
		return true;
	}
	if (consume(CHAR)) {
		return true;
	}
	if (consume(STRING)) {
		return true;
	}
	if (consume(LPAR)) {
		if (expr()) {
			if (consume(RPAR)) {
				return true;
			}
			else tkerr("Expresie invalida sau lipseste ) .");
		}
	}
	iTk = start;
	return false;
}


void parse(Token *tokens){
	iTk=tokens;
	if(!unit())tkerr("syntax error");
}



