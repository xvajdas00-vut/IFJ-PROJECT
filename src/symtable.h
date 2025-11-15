/**
 * @file symtable.h
 * @author Ondrej Prazak (xprazao00)
 * @brief symtable for IFJcode25
 *
 * @copyright Copyright (c) 2025
 *
 */
#define HT_SIZE 16
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

typedef struct Symbol{
    char * name;
    TypeKind type;
    SymbolKind kind;
    int scope; // for debug?
    int line_of_code; // for debug? - tell the user which line the error is
    int num_of_params; // for functions
    Symbol * next; // used for hashTable
}Symbol;

typedef enum{
    TYPE_STRING,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_FUNC,
    TYPE_ARRAY,
    TYPE_CLASS,
    TYPE_VOID,
} TypeKind;

typedef enum{
    SYM_VAR,
    SYM_PARAM,
    SYM_FUNC,
    SYM_CLASS,
    SYM_CONST,
}SymbolKind;

typedef struct HashTableLL HashTableLL;
typedef struct {
    Symbol * table[HT_SIZE];            // vlastní hash tabulka
    HashTableLL *prev;     // ukazatel na vyšší scope
    HashTableLL *next;     // ukazatel na další nižší scope
} HashTableLL;

/**
 * @brief create copy of a give string
 * @param s copy and allocate given string 
 * 
 */
char *strdup_safe(const char *s);

/**
 * @brief Copy first parameter into second parameter
 * @param symbol copy this symbol
 * @param copyHere copy into this symbol
 */
void duplicateSymbolValues(Symbol * symbol, Symbol * copyHere);

/** 
 *
 * @brief Initialize the hashtable linked list or insert hashtable to the end of linked list
 * @param list - linked list of hashtables
*/
void createNewScope(HashTableLL **list);

/**
 * @brief Get hash for indexing in hashtable
 * @param name string to generate hash for
 */
int getHash(char *name);
/**
 * @brief Search symbol in given hashtable
 * @param table hashtable to search in
 * @param name try to find symbol with this name
 */
Symbol * searchSymbol(Symbol **table, char *name);

/**
 * @brief return symbol type of given name, returns -1 if false
 * @param table search symbol->type in a given Hashtable
 * @param name search symbol with given name
 */
int searchSymbolType(Symbol **table, char *name);

/**
 * @brief create or update a value inside the table
 * @param table hashtable to search in
 * @param symbol create/update the symbol with given name
 */
bool insertSymbol(Symbol ** table, Symbol * symbol);
/**
 * @brief delete/free hashtable
 * @param table - hashtable
 * 
 */
void deleteScope(Symbol **table);

/**
 * @brief Update symbol values in the 2nd parameter
 * @param symbol new symbol values
 * @param copyHere copy values into this pointer
 */
void updateSymbolValues(Symbol * symbol, Symbol * copyHere);

/**
 * @brief create a new symbol on the heap
 * @param symbol copy/create given symbol on the heap
 */
Symbol * allocateSymbol(Symbol * symbol);

/**
 * @brief Delete whole linked list of hashtables
 * 
 */
void deleteAllScopes(HashTableLL **list);

/**
 * @brief Search from the last scope to the top
 * @param list linked list of hashtables
 * @param symbol find symbol of this name
 */
Symbol * searchSymbolInAllScopes(HashTableLL **list, char * name);

