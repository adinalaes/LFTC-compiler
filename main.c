#include <stdio.h>
#include "utils.h"
#include "lexer.h"
#include "parser.h"

int main() {
	char* inbuf = loadFile("tests/test1.txt");
	puts(inbuf);

	Token* list = tokenize(inbuf);

	showTokens(list);

	pushDomain();

	parse(list);

	showDomain(symTable, "global");

	dropDomain();

	return 0;
}




