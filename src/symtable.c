/**
 * @file symtable.c
 * @author Ondrej Prazak (xprazao00)
 * @brief symtable for IFJcode25
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "symtable.h"

 char *strdup_safe(const char *s) {
    if (s == NULL) return NULL;
    size_t len = strlen(s) + 1;
    char *copy = malloc(len);
    if (copy != NULL) {
        memcpy(copy, s, len);
    }
    return copy;
}

void createNewScope(HashTableLL **list)
{
    HashTableLL *new_table = malloc(sizeof(HashTableLL));
    if (new_table == NULL) {
        printf("Error: allocation failed\n");
        return;
    }

    // inicializace
    for (int i = 0; i < HT_SIZE; i++)
        new_table->table[i] = NULL;

    new_table->next = NULL;

    if (*list == NULL) { // prázdný seznam
        new_table->prev = NULL;
        *list = new_table;
    } else {
        // najdi konec seznamu
        HashTableLL *current = *list;
        while (current->next != NULL)
        { current = current->next; }
        current->next = new_table;
        new_table->prev = current;
    }
}

int getHash(char *name)
{
  int result = 1;
  int length = strlen(name);
  for (int i = 0; i < length; i++) {
    result += name[i];
  }
  return (result % HT_SIZE);
}

Symbol * searchSymbol(Symbol **table, char *name)
{
  int index = getHash(name);
  Symbol * symbol = table[index];

  while (symbol != NULL){
    if(strcmp(symbol->name, name) == 0){
      return symbol; // symbol byl nalezen
    }
    symbol = symbol->next; // hledej dál (prohledávání synonym)
  }
  return NULL; // symbol nebyl nalezen
}

int searchSymbolType(Symbol **table, char *name)
{
  int index = getHash(name);
  Symbol * symbol = table[index];

  while (symbol != NULL){
    if(strcmp(symbol->name, name) == 0){
      return symbol->type; // symbol byl nalezen
    }
    symbol = symbol->next; // hledej dál (prohledávání synonym)
  }
  return -1; // symbol nebyl nalezen
}


void updateSymbolValues(Symbol * symbol, Symbol * copyHere)
{
    // name should not be changed
    copyHere->type = symbol->type;
    copyHere->kind = symbol->kind;
    copyHere->line_of_code = symbol->line_of_code;
    copyHere->scope = symbol->scope;
    copyHere->num_of_params = symbol->num_of_params;
    // next is not copied
}

Symbol * allocateSymbol(Symbol * symbol){
    Symbol * newSymbol = malloc(sizeof(Symbol));
    newSymbol->name = strdup_safe(symbol->name);
    newSymbol->type = symbol->type;
    newSymbol->kind = symbol->kind;
    newSymbol->line_of_code = symbol->line_of_code;
    newSymbol->scope = symbol->scope;
    newSymbol->num_of_params = symbol->num_of_params;
    return newSymbol;
}

bool insertSymbol(Symbol ** table, Symbol * symbol)
{
  
  if(table == NULL || symbol->name == NULL) return false; // kontrola parametrů

  Symbol *found = searchSymbol(table, symbol->name);
  if (found != NULL){ // symbol nalezen v tabulce
    updateSymbolValues(symbol, found);
    return true;
  }else{ // daný symbol v tabulce není

    found = allocateSymbol(symbol);
    if(found == NULL) return false; //alokace selhala
    int index = getHash(found->name);
    found->next = table[index];

    table[index] = found; // vložení na začátek seznamu
    return true;
  }

}

void deleteScope(Symbol **table)
{
    for (int i = 0; i < HT_SIZE; i++) { // iterate all indexes of hashtable
        Symbol *current = table[i];
        Symbol *next;
        while (current != NULL) { // free the whole list of synonyms on the index
            next = current->next;
            free(current->name);
            free(current);
            current = next;
        }
        table[i] = NULL; 
}
}

void deleteAllScopes(HashTableLL **list)
{
    HashTableLL *current = *list;
    HashTableLL *next;

    while (current != NULL) {
        next = current->next;
        deleteScope(current->table);
        free(current);
        current = next;
    }

    *list = NULL;  
}

Symbol * searchSymbolInAllScopes(HashTableLL **list, char * name){

     if (list == NULL || *list == NULL) return NULL;
        
    HashTableLL *current = *list;

    while (current->next != NULL) 
    {
        current = current->next; // go to end of list
    }

    while(current != NULL) // search from most recent scope to older
    {
        Symbol *found = searchSymbol(current->table, name);
        if (found != NULL) {
            return found; // našel
        }
        current = current->prev;
    }

    return NULL;

}

