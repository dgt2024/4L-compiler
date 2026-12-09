#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

enum tokenType {
	IDENTIFIER, NUMBER,
	CHAR_EOF, CHAR_HLS, CHAR_LLS,
	CHAR_ARRS, CHAR_ARRE, CHAR_ENDL,
	OBJ_FUNC, OBJ_VAR,
	SUB_SET,
	TYPE_DWORD, TYPE_WORD, TYPE_BYTE
};

struct Token {
	char* compare;
	enum tokenType type;
};

struct Token tokenList[] = {
	{ ":", CHAR_HLS },
	{ ",", CHAR_LLS },
	{ "{", CHAR_ARRS },
	{ "}", CHAR_ARRE },
	{ ";", CHAR_ENDL },
	{ "func", OBJ_FUNC },
	{ "var", OBJ_VAR },
	{ "set", SUB_SET },
	{ "dword", TYPE_DWORD },
	{ "word", TYPE_WORD },
	{ "byte", TYPE_BYTE }
};

struct TokenData {
	enum tokenType type;
	int line;
	int column;
	char* data;
	int size;
	struct TokenData* n;
};
struct TokenData* ctoken;

void tokenize(char* file) {
	FILE* fpin;
	char* line = NULL;
	size_t len = 0;
	ssize_t read;
	fpin = fopen(file, "r");
	ctoken = malloc(sizeof(struct TokenData));
	struct TokenData* code = ctoken;

	if(!fpin) exit(EXIT_FAILURE);

	int linenum = 0;
	while((read = getline(&line, &len, fpin)) != -1) {
		linenum++;
		char* cptr = line;
		while(cptr - line < read) {
			printf("%x\n", *cptr);
			if(isspace(*cptr) || iscntrl(*cptr)) {
				printf("blank!\n");
				cptr++;
				goto _endtoken;
			}
			unsigned int a;
			for(a = 0; a < (sizeof(tokenList) / sizeof(struct Token)); a++) {
				if(!strncmp(cptr, tokenList[a].compare, strlen(tokenList[a].compare))) {
					if(isalnum(cptr[strlen(tokenList[a].compare)]))
						continue;
					code->type = tokenList[a].type;
					code->line = linenum;
					code->column = cptr - line + 1;
					code->n = malloc(sizeof(struct TokenData));
					code = code->n;
					code->type = CHAR_EOF;

					printf("%c\n", *cptr);
					cptr += strlen(tokenList[a].compare);
					goto _endtoken;
				}
			}
			
			if(isdigit(*cptr)) {
				char* num;
				long x = strtol(cptr, &num, 0);
				code->type = NUMBER;
				code->line = linenum;
				code->column = cptr - line + 1;
				code->data = malloc(sizeof(long));
				memcpy(code->data, &x, sizeof(long));
				printf("Number %ld!\n", *(long*)code->data);

			
				code->n = malloc(sizeof(struct TokenData));
				code = code->n;
				code->type = CHAR_EOF;
			
				cptr = num;
				goto _endtoken;
			}

			printf("%.*s\n", strcspn(cptr, " :;,.{}\n"), cptr);

			code->type = IDENTIFIER;
			code->line = linenum;
			code->column = cptr - line + 1;
			code->size = strcspn(cptr, " :;,.{}\n");
			code->data = malloc(code->size);
			memcpy(code->data, cptr, code->size);
			
			code->n = malloc(sizeof(struct TokenData));
			code = code->n;
			code->type = CHAR_EOF;

			cptr += strcspn(cptr, " :;,.{}\n");
			_endtoken:;	
		}
	}
	
	fclose(fpin);
	if(line) free(line);
}

void err(struct TokenData* code, char* errmsg) {
	printf("Error: %s at %d:%d\n", errmsg, code->line, code->column);
	exit(1);
}

int T_istype(enum tokenType t) {
	switch(t) {

	case TYPE_DWORD:
		return 4;

	case TYPE_WORD:
		return 2;

	case TYPE_BYTE:
		return 1;

	default:
		return 0;
	}
}

enum ASTType {
	AST_FUNC, AST_ROOT, AST_VARIABLE, AST_SETVAR,
	AST_VALUE, AST_NUMBER
};

struct ASTCode {
	struct TokenData* code;
	enum ASTType type;
	void* data;
	struct ASTCode* n;	
};

struct ASTArray {
	struct TokenData* data;
	struct ASTArray* n;
};

struct ASTFunction {
	struct ASTCode* code;
	struct ASTArray* in;
	struct ASTArray* out;
	char* name;
};

struct ASTVariable {
	int size;
	char* name;
};

struct ASTValue {
	enum ASTType type;
	void* data;
};

struct ASTSetVar {
	char* name;
	struct ASTValue* value;
};

struct ASTNest {
	struct ASTCode* code;
	enum ASTType type;
};

struct ASTCode* codeTree;
void stree() {
	printf("Tokenizing! %d\n", ctoken->type);
	codeTree = malloc(sizeof(struct ASTCode));
	struct TokenData* code = ctoken;
	struct ASTCode* x = codeTree;
	struct ASTValue* dx;

	struct ASTNest nestArr[256];
	uint8_t nestCount = 0;

	nestArr[nestCount].type = AST_ROOT;

	while(code->type != CHAR_EOF) {
		switch(nestArr[nestCount].type) {
		case AST_FUNC:
		case AST_ROOT:
			switch(code->type) {
			case OBJ_FUNC:
				code = code->n;
				x->code = code;
				x->type = AST_FUNC;
				x->data = malloc(sizeof(struct ASTFunction));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTFunction* func = x->data;
				func->code = malloc(sizeof(struct ASTCode));
				func->in = malloc(sizeof(struct ASTArray));
				func->out = malloc(sizeof(struct ASTArray));

				nestArr[nestCount++].code = x->n;
				nestArr[nestCount].type = AST_FUNC;

				struct ASTArray* d;

				d = func->in;
				while(T_istype(code->type)) {
					d->data = code;
					d->n = malloc(sizeof(struct ASTArray));
					d = d->n;
					code = code->n;
				}

				printf("%d\n", code->type);

				if(code->type != CHAR_HLS)
					err(code, "Expected HLS");
				code = code->n;

				d = func->out;
				while(T_istype(code->type)) {
					d->data = code;
					d->n = malloc(sizeof(struct ASTArray));
					d = d->n;
					code = code->n;
				}

				if(code->type != CHAR_HLS)
					err(code, "Expected HLS");
				code = code->n;

				if(code->type != IDENTIFIER)
					err(code, "Expected Function Identifier");

				func->name = code->data;
				printf("Function! %s\n", (char*)code->data);
		
				code = code->n;

				if(code->type != CHAR_ARRS)
					err(code, "Expected '{'");
				code = code->n;
				break;

			case OBJ_VAR:
				code = code->n;
				x->code = code;
				x->type = AST_VARIABLE;
				x->data = malloc(sizeof(struct ASTVariable));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTVariable* var = x->data;

				var->size = T_istype(code->type);
				if(!var->size)
					err(code, "Expected Type in Variable Definition");
				code = code->n;

				if(code->type != IDENTIFIER)
					err(code, "Expected Identifier in Variable Definition");
			
				var->name = code->data;
				code = code->n;

				if(code->type != CHAR_ENDL)
					err(code, "Expected ENDL symbol after Variable Definition");
				code = code->n;

				printf("Variable[%d]! %s\n", var->size, var->name);
				break;

			case SUB_SET:
				code = code->n;
				x->code = code;
				x->type = AST_SETVAR;
				x->data = malloc(sizeof(struct ASTSetVar));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTSetVar* set = x->data;

				if(code->type != IDENTIFIER)
					err(code, "Expected Identifier in Variable Set");

				set->name = code->data;
				set->value = malloc(sizeof(struct ASTValue));
				code = code->n;

				dx = (struct ASTValue*)set->value;

				nestArr[nestCount++].code = x->n;
				nestArr[nestCount].type = AST_VALUE;

				printf("Set %s!\n", set->name);
				break;
			
			case CHAR_ARRE:
				switch(nestArr[nestCount].type) {
				case AST_FUNC:
					x = nestArr[nestCount].code;
					break;
				default:
					err(code, "Nest Exit Error");
					break;
				}

				nestCount--;
				code = code->n;
				break;
			default:
				err(code, "Unknown Token");
				exit(1);
			}
			break;
		case AST_VALUE:
			switch(code->type) {
			case NUMBER:
				printf("num %ld\n", *(long*)code->data);
				dx->type = AST_NUMBER;
				dx->data = code->data;
				code = code->n;
				break;
			case CHAR_ENDL:
				nestCount--;
				code = code->n;
				break;
			default:
				printf("%d\n", code->type);
				err(code, "Unexpected Object in Value");
			}
			break;
		default:
			err(code, "Impossible Error");
		}
	}
}

char* buff;
void irgen() {
	
}

int main(int argc, char** argv) {
	if(argc != 2)
		printf("Arg\n");
	tokenize(argv[1]);
	stree();
}
