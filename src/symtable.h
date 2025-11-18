/**
 * @file symtable.h
 * @author Ondrej Prazak (xprazao00)
 * @brief symtable for IFJcode25
 *
 * @copyright Copyright (c) 2025
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern struct Symbol *const TOMBSTONE;


typedef enum
{
    SYM_VAR,
    SYM_PARAM,
    SYM_FUNC,
    SYM_CLASS,
    SYM_CONST,
} SymbolKind;

typedef enum
{
    TYPE_INT = 1 << 0,     // 0001
    TYPE_STRING = 1 << 1,  // 0010
    TYPE_FLOAT = 1 << 2,   // 0100
    TYPE_NULL = 1 << 3,    // 1000
} ExprType;


typedef struct Symbol
{
    char *name;
    SymbolKind kind;
    ExprType expressionType;
    int scopeID;
    int numOfParams;
} Symbol;

typedef struct HashTable
{
    Symbol **table;
    int size;
    int currentSize;
    int currentScopeID;
} HashTable;

typedef struct SymTableStack {
    HashTable **tables;
    int capacity;
    int top;
} SymTableStack;
/**
 * @brief Create Symtable Stack
 * @param initial_capacity set table count capacity
 * 
 */
SymTableStack *createSymTableStack(int initial_capacity);
/**
 *  @brief Push hashtable/symtable on top of symtableStack
 *  @param stack stack to insert to
 *  @param ht table to insert
 */
void pushSymTable(SymTableStack *stack, HashTable *ht);
/**
 * @brief Deletes top of stack
 * @param stack
 */
HashTable* popSymTable(SymTableStack *stack);
/**
 * @brief returns symtable at specified index(scope depth)
 * @param stack 
 * @param index
 */
HashTable* getSymTableAt(SymTableStack *stack, int index);
/**
 * @brief Unallocate SymTableStack structure
 * @param stack  
 */
void freeSymTableStack(SymTableStack *stack);

/**
 * @brief Creates (Hashtable *) of size
 *
 * @param size size of table
 * @return HashTable*
 */
HashTable *createSymTable(int size);

/**
 * @brief Doubles capacity of Hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDoubleCapacity(HashTable *ht);

/**
 * @brief Get hash for a given string
 *
 * @param str receive hash for this string
 * @param size Specifies modulo of hash
 * @return int
 */
int getHash(char *str, int size);

/**
 * @brief Insert/Update given symbol
 *
 * @param ht hashtable
 * @param sym symbol to Insert/Update
 * @return int
 */
int symtableInsertSymbol(HashTable *ht, Symbol *sym);

/**
 * @brief Delete and Unallocate given hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDeleteTable(HashTable *ht);

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param ht hashtable
 * @param name Delete symbol with this name
 * @return int
 */
int symtableDeleteSymbol(HashTable *ht, char *name);

/**
 * @brief Update Symbol values
 *
 * @param dest input new values here
 * @param src get new values from here
 */
void updateSymbol(Symbol *dest, Symbol *src);



/**
 * @brief Update Symbol->type
 *
 * @param dest input new value here
 * @param type new type
 */
void updateSymbolType(Symbol *dest, ExprType type);

/**
 * @brief Update Symbol->num_of_params
 *
 * @param dest input new value here
 * @param numOfParams new nums_of_params
 */
void updateSymbolParamsCount(Symbol *dest, int numOfParams);

/**
 * @brief Update Symbol->lineOfCode
 *
 * @param dest input new value here
 * @param lineOfCode new lineOfCode
 */
void updateSymbolLineOfCode(Symbol *dest, int lineOfCode);

/**
 * @brief Creates a new Symbol
 *
 * @param name Symbol->name
 * @param type Symbol->type
 * @param kind Symbol->kind
 * @param scope Symbol->scope
 * @param lineOfCode Symbol->lineOfCode
 * @param numOfParams Symbol->numOfParams
 * @return Symbol*
 */
Symbol *createSymbol(char *name, ExprType type, SymbolKind kind, int scope,
    int lineOfCode, int numOfParams);

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param symbol Delete this symbol
 */
void freeSymbol(Symbol *symbol);

/**
 * @brief 
 * @param ht search this table
 * @param name find item with this name
 */
Symbol *searchSymbolInTable(HashTable *ht, char *name);