#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

enum tokenType {
	IDENTIFIER, NUMBER, STRING,
	CHAR_EOF, CHAR_HLS, CHAR_LLS,
	CHAR_ARRS, CHAR_ARRE, CHAR_ENDL,
	OBJ_FUNC, OBJ_VAR, OBJ_ASM,
	OBJ_ARGS, OBJ_RETURN,
	SUB_SET, SUB_CALL,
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
	{ "asm", OBJ_ASM },
	{ "argument", OBJ_ARGS },
	{ "return", OBJ_RETURN },
	{ "set", SUB_SET },
	{ "call", SUB_CALL },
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
			else if(*cptr == '\"') {
				cptr++;
				printf("String!\n");
				code->type = STRING;
				code->line = linenum;
				code->column = cptr - line + 1;
				code->data = malloc(strcspn(cptr, "\"\n"));
				memcpy(code->data, cptr, strcspn(cptr, "\"\n"));

				code->n = malloc(sizeof(struct TokenData));
				code = code->n;
				code->type = CHAR_EOF;

				cptr += strcspn(cptr, "\"\n") + 1;
				goto _endtoken;
			}
			printf("%.*s\n", (int)strcspn(cptr, " :;,.{}\n"), cptr);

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
	AST_VALUE, AST_NUMBER, AST_END, AST_ASM, AST_ARGS,
	AST_RETURN, AST_CALL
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

struct ASTEnd {
	struct ASTCode* code;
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

	while(1) {
		printf("T=%d\n", code->type);
		switch(nestArr[nestCount].type) {
		case AST_FUNC:
		case AST_ROOT:
			switch(code->type) {
			case OBJ_RETURN:
				code = code->n;
				x->code = code;
				x->type = AST_RETURN;
				x->data = malloc(sizeof(struct ASTArray));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTArray* i = x->data;
				while(code->type == IDENTIFIER) {
					i->data = code;
					i->n = malloc(sizeof(struct ASTArray));
					i = i->n;
					code = code->n;
				}

				if(code->type != CHAR_ENDL)
					err(code, "Expected ENDL after Return");
				x = x->n;
				break;
			case OBJ_ARGS:
				code = code->n;
				x->code = code;
				x->type = AST_ARGS;
				x->data = malloc(sizeof(struct ASTArray));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTArray* i2 = x->data;
				while(code->type == IDENTIFIER) {
					i2->data = code;
					i2->n = malloc(sizeof(struct ASTArray));
					i2 = i2->n;
					code = code->n;
				}

				if(code->type != CHAR_ENDL)
					err(code, "Expected ENDL after Arguments");
				x = x->n;
				break;
			case OBJ_ASM:
				code = code->n;

				x->code = code;
				x->type = AST_ASM;
				x->n = malloc(sizeof(struct ASTCode));

				printf("%d", code->type);
				if(code->type != STRING)
					err(code, "Expected String after Assembly");

				x->data = code->data;
				code = code->n;

				if(code->type != CHAR_ENDL)
					err(code, "Expected ENDL after Assembly");

				x = x->n;
				break;
			case OBJ_FUNC:
				code = code->n;
				x->code = code;
				x->type = AST_FUNC;
				x->data = malloc(sizeof(struct ASTFunction));
				x->n = malloc(sizeof(struct ASTCode));

				struct ASTFunction* func = x->data;
				func->code = malloc(sizeof(struct ASTCode));

				x = func->code;
				nestArr[nestCount++].code = x->n;
				nestArr[nestCount].type = AST_FUNC;

				if(code->type != IDENTIFIER)
					err(code, "Expected Function Identifier");

				func->name = code->data;
				printf("Function! %s\n", (char*)code->data);
		
				code = code->n;

				if(code->type != CHAR_ARRS)
					err(code, "Expected '{'");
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

				printf("Variable[%d]! %s\n", var->size, var->name);
				x = x->n;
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

				dx = (struct ASTValue*)set->value;

				nestArr[nestCount++].code = x->n;
				nestArr[nestCount].type = AST_VALUE;

				printf("Set %s!\n", set->name);
				x = x->n;
				break;
			case SUB_CALL:
				code = code->n;
				x->code = code;
				x->type = AST_CALL;
				x->n = malloc(sizeof(struct ASTCode));

				if(code->type != IDENTIFIER)
					err(code, "Expected Identifier in Call");

				x->data = code->data;
				code = code->n;

				if(code->type != CHAR_ENDL)
					err(code, "Expected ENDL in Call");

				printf("Calling!\n");
				x = x->n;
				break;
			case CHAR_ARRE:
				switch(nestArr[nestCount].type) {
				case AST_FUNC:
					x->code = code;
					x->type = AST_END;
					x->data = malloc(sizeof(struct ASTEnd));

					struct ASTEnd* end = x->data;

					x = nestArr[nestCount].code;
					end->code = x;
					nestCount--;
					x = x->n;
					break;
				default:
					err(code, "Nest Exit Error");
					break;
				}
				break;
			case CHAR_EOF:
				return;
			default:
				err(code, "Unknown Token");
				exit(1);
			}
			break;
		case AST_VALUE:
			switch(code->type) {
			case NUMBER:
				if(code->n->type == CHAR_ENDL) {
					printf("num %ld\n", *(long*)code->data);
					dx->type = AST_NUMBER;
					dx->data = code->data;
					code = code->n;
					nestCount--;
				}
				break;
			default:
				printf("%d\n", code->type);
				err(code, "Unexpected Object in Value");
			}
			break;
		default:
			err(code, "Impossible Error");
		}
		if(code->type == CHAR_EOF)
			return;
		code = code->n;
	}
}

char* regArray[] = {
	0, "eax", "ecx", "edx", "ebx", "esi", "edi"
};

void irgen(char* file) {
	printf("Generating IR!\n");
	FILE* fp = fopen(file, "w");
	struct ASTCode* code = codeTree;
	struct ASTValue* data;
	char* modname; int modtmem;
	int nestc = 0;
	int modstage = 0; int regnum = 0; int regdone = 0;
	while(code) {
		switch(modstage) {
		case 0:
			switch(code->type) {
			case AST_CALL:
				fprintf(fp, "\tcall _%s\n", (char*)code->data);
				code = code->n;
				break;
			case AST_RETURN:{
				struct ASTArray* arr = code->data;
				int arrc = 1;
				while(arr->n) {
					fprintf(fp, "\tmov %s, dword[ebp+_%s.%s]\n", regArray[arrc], modname, arr->data->data);
					arr = arr->n;
					arrc++;
				}
				code = code->n;
				break;
			}
			case AST_ARGS:{
				struct ASTArray* arr = code->data;
				int arrc = 1;
				while(arr->n) {
					fprintf(fp, "_%s.%s equ %d\n", modname, arr->data->data, modtmem);
					fprintf(fp, "\tmov dword[ebp+_%s.%s], %s\n", modname, arr->data->data, regArray[(sizeof(regArray) / sizeof(char*)) - arrc]);
					arr = arr->n;
					modtmem += 4;
					arrc++;
				}
				code = code->n;
				break;
			}
			case AST_ASM:
				fprintf(fp, "%s\n", (char*)(code->data));
				code = code->n;
				break;
			case AST_FUNC:
				nestc++;
				modname = ((struct ASTFunction*)(code->data))->name;
				fprintf(fp, "_%s: \n", modname);
				fprintf(fp, "\tpush ebp\n");
				fprintf(fp, "\tmov ebp, esp\n");
				fprintf(fp, "\tadd ebp, _4L_%s.TMEM\n", modname);
				code = ((struct ASTFunction*)(code->data))->code;
				modtmem = 0;
				break;
			case AST_VARIABLE:
				fprintf(fp, "_%s.%s equ %d\n", modname,
					((struct ASTVariable*)(code->data))->name, modtmem);
				modtmem += ((struct ASTVariable*)(code->data))->size;
				code = code->n;
				break;
			case AST_SETVAR:
				if(regdone) {
					fprintf(fp, "\tmov dword[ebp+_%s.%s], %s\n", modname,
						((struct ASTSetVar*)(code->data))->name,
						regArray[1]);
					code = code->n;
				}
				else {
					data = ((struct ASTSetVar*)(code->data))->value;
					modstage = 1;
					regnum = 1;
				}
				break;
			case AST_END:
				nestc--;
				if(nestc == -1)
					return;
				fprintf(fp, "_4L_%s.TMEM equ %d\n", modname, modtmem);
				fprintf(fp, "\tpop ebp\n");
				fprintf(fp, "\tret\n");
				break;
			default:
				err(code->code, "Undefined");
			}
			break;
		case 1:
			switch(data->type) {
			case AST_NUMBER:
				fprintf(fp, "\tmov %s, 0x%08lx\n", regArray[regnum],
					*(long*)(data->data));
				regnum--;
				break;
			default:
				err(code->code, "Unknown");
			}

			if(!regnum) {
				modstage = 0;
				regdone = 1;
			}

			break;
		}
		fflush(fp);
	}
}

int main(int argc, char** argv) {
	if(argc != 4)
		printf("Arg\n");
	tokenize(argv[1]);
	stree();
	irgen(argv[2]);
	char sysexec[32];
	sprintf(sysexec, "nasm -fbin %s -o %s", argv[2], argv[3]);
	system(sysexec);
}
