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
  int index = get_hash(name);
  Symbol * item = table[index];

  while (item != NULL){
    if(strcmp(item->name, name) == 0){
      return item; // item nalezen
    }
    item = item->next; // hledej dál (prohledávání synonym)
  }
  return NULL;
}

void duplicateSymbolValues(Symbol * symbol, Symbol * copyHere)
{
    
    copyHere->name = strdup_safe(symbol->name);
    copyHere->kind = symbol->kind;
    copyHere->line_of_code = symbol->line_of_code;
    copyHere->scope = symbol->scope;
    copyHere->next = symbol->next;
    
}

bool insertSymbol(Symbol ** table, Symbol * symbol)
{
  
  if(table == NULL || symbol->name == NULL) return false; // kontrola parametrů

  Symbol *found = ht_search(table, symbol->name);
  if (found != NULL){ // key nalezen v tabulce
    duplicateSymbolValues(symbol, found);
    return true;
  }else{ // daný key v tabulce není
    found = malloc(sizeof(Symbol));
    if(found == NULL) return false; //alokace selhala

    duplicateSymbolValues(symbol, found);
    int index = get_hash(found->name);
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
        ht_delete(current->table);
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
        Symbol *found = ht_search(current->table, name);
        if (found != NULL) {
            return found; // našel
        }
        current = current->prev;
    }

    return NULL;

}