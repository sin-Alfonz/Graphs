#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <windows.h>
#include <locale.h>
#include <wchar.h>

typedef struct Connection {
    struct City* dst;
    int drt;   
} Connection;

typedef struct City {
    char* name;
    Connection** cns;
    int capacity;
    int size;
    int id;
} City;

typedef struct CityNode {
    City* city;
    struct CityNode* nxt;
} CityNode;

typedef struct CityList {
    struct CityNode* first;
} CityList;

typedef struct StringNode {
    char* str;
    struct StringNode* nxt;
} StringNode;

typedef struct StringList {
    struct StringNode* first;
} StringList;

typedef struct Path {
    struct City *to; //Current
    struct City *from;
    int drt;
} Path;

typedef struct ArrHeap {
    Path* paths;
    int size; // current number of elements
    int capacity;
} ArrHeap;

int hash(char *name, int mod);
int* init_reader(char* file, int buffer);
CityList** init_map(char *file, int buffer, int lines, int mod, bool bidirect);
int add_connection(CityList** map, int mod, char* src, char* dst, Connection* c, bool bidirect, int* id_counter);
void ext_connection_arr(City* city);
void trim_connection_arr(City* city);
City* lookup(CityList** map, char* name, int mod);
long long ellapsed(LARGE_INTEGER *start, LARGE_INTEGER *stop);
int shortest0(City* from, City* to, int limit);
char* corrupt_str(char* origin);
int shortest1(City* from, City *to, int cities);
int shortest1_rec(City* from, City* to, City** path, int k);
int add_str_node(StringList* slist, char* str);
void free_slist(StringList* slist);
int shortest2(City* from, City* to, int cities);
int shortest2_rec(City* from, City* to, City** path, int k, int* max, int acc);
ArrHeap* create_arrheap(int capacity);
void free_arrheap(ArrHeap *hp);
void rise(ArrHeap *hp, int i);
void arr_add(ArrHeap *hp, Path path);
int sink(ArrHeap *hp, int i);
Path arr_dequeue(ArrHeap *hp);
int arr_push(ArrHeap *hp, int incr);
int shortest3(City* from, City* to, int cities);
int shortest3_rec(City* from, City* to, Path* done, ArrHeap* q);


int main(int argc, char*argv[]) {
    char* filename = "trains.csv";
    int buffer = 420;
    int* file_dat = init_reader(filename, buffer);
    int lines = file_dat[0];
    int mod = 1.0 * file_dat[1];
    bool bidirect = true;
    LARGE_INTEGER start;
    LARGE_INTEGER stop;
    double duration;
    CityList** map = init_map(filename, buffer, lines, mod, bidirect);
    printf("Cities: %d\n", file_dat[1]);

    if(argc != 3) {
        printf("usage: %s <from> <to>\n", argv[0]);
        exit(1);
    }

    City* from = lookup(map, corrupt_str(argv[1]), mod);
    City* to = lookup(map, corrupt_str(argv[2]), mod);
    if(from == NULL) printf("Source city not found in database\n");
    if(to == NULL) printf("Destination city not found in database\n");
    //int limit = atoi(argv[3]);

    QueryPerformanceCounter(&start);
    int s = shortest3(from, to, file_dat[1]);
    QueryPerformanceCounter(&stop);
    duration = ((double)ellapsed(&start, &stop));

    if (s > 0){
        printf("shortest path %d found in %.2fns\n", s, duration);
    }else{
        printf("no path found\n");
    }
    return 0;
}

long long ellapsed(LARGE_INTEGER *start, LARGE_INTEGER *stop) {
    static LARGE_INTEGER frequency = {0};
    if (frequency.QuadPart == 0) {
        QueryPerformanceFrequency(&frequency); //ticks per second
    }
    return (stop->QuadPart - start->QuadPart) * 1000000000 / frequency.QuadPart;
}

char* corrupt_str(char* origin) {// CP1252 (console) -> UTF-16 (wide char) -> UTF-8 (short char)
    int wlen = MultiByteToWideChar(1252, 0, origin, -1, NULL, 0);
    wchar_t* wide = (wchar_t*)malloc(sizeof(wchar_t) * wlen);
    MultiByteToWideChar(1252, 0, origin, -1, wide, wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, wide, -1, NULL, 0, NULL, NULL);
    char* rst = (char*)malloc(sizeof(char) * ulen);
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, rst, ulen, NULL, NULL);
    free(wide);
    return rst;
}

int hash(char *name, int mod){
    int h = 0;
    int i = 0;
    char c = 0;
    while(name[i] != 0) {
        c = abs(name[i]);
        h = (h*31 + c) % mod;
        i++;
    }
    return h;
}

int* init_reader(char* file, int buffer){ //[0] lines; [1] cities
    StringList* slist = (StringList*)malloc(sizeof(StringList));
    slist->first = NULL;
    int* rst = (int*)malloc(sizeof(int)*2);
    rst[1] = 0;
    FILE *fptr = fopen(file, "r");
    if(fptr == NULL){
        printf("Couldn't open file.");
        rst[0] = -1;
        rst[1] = -1;
        return rst;
    }
    int lines = 0;
    char *lineptr = malloc(sizeof(char)*buffer);
    while(fgets(lineptr, buffer, fptr) != NULL){
        lines++;
        char* src = strdup(strtok(lineptr, ","));
        rst[1] += add_str_node(slist, src);
        char* dst = strdup(strtok(NULL, ","));
        rst[1] += add_str_node(slist, dst);
    }
    free_slist(slist);
    fseek(fptr, 0, SEEK_SET);
    free(lineptr);
    fclose(fptr);
    rst[0] = lines;
    return rst;
}

int add_str_node(StringList* slist, char* str){
    StringNode* nd = slist->first;
    if(nd == NULL){
       slist->first = (StringNode*)malloc(sizeof(StringNode));
       slist->first->str = str;
       slist->first->nxt = NULL;
       return 1;
    }
    if(strcmp(nd->str, str) == 0) return 0;
    while(nd->nxt != NULL){
        if(strcmp(nd->nxt->str, str) == 0) return 0;
        nd = nd->nxt;
    }
    nd->nxt = (StringNode*)malloc(sizeof(StringNode));
    nd->nxt->str = str;
    nd->nxt->nxt = NULL;
    return 1;
}

void free_slist(StringList* slist){
    StringNode* nd = slist->first;
    while(nd != NULL){
        free(nd->str);
        StringNode* nxt = nd->nxt;
        free(nd);
        nd = nxt;
    }
    free(slist);
}

CityList** init_map(char *file, int buffer, int lines, int mod, bool bidirect){
    int counter = 0;
    int id_counter = 0;
    FILE* fptr = fopen(file, "r");
    if(fptr == NULL){
        printf("Couldn't open file.");
        return NULL;
    }
    char* lineptr = (char*)malloc(sizeof(char)*buffer);
    CityList** map = (CityList**)malloc(sizeof(CityList*)*mod);
    for(int i = 0; i < mod; i++){
        map[i] = (CityList*)malloc(sizeof(CityList));
        map[i]->first = NULL;
    }

    for(int i = 0; i < lines; i++){
        fgets(lineptr, buffer, fptr);
        Connection* c = (Connection*)malloc(sizeof(Connection));
        char* src = strdup(strtok(lineptr, ","));
        char* dst = strdup(strtok(NULL, ","));
        c->drt = atoi(strtok(NULL, ","));
        counter += add_connection(map, mod, src, dst, c, bidirect, &id_counter);
    }

    for(int i = 0; i < mod; i++){
        CityNode* nd = map[i]->first;
        while(nd != NULL){
            trim_connection_arr(nd->city);
            nd = nd->nxt;
        }
    }
    free(lineptr);
    fclose(fptr);
    printf("Map ready, collisions: %d\n", counter);
    return map;
}

int add_connection(CityList** map, int mod, char* src, char* dst, Connection* c, bool bidirect, int* id_counter){
    int counter = 0;
    int index = hash(src, mod);
    CityNode* nd = map[index]->first;
    City* source = NULL;
    bool found = false;
    if(nd == NULL){
        map[index]->first = (CityNode*)malloc(sizeof(CityNode));
        map[index]->first->city = (City*)malloc(sizeof(City));
        map[index]->first->city->size = 1;
        map[index]->first->city->capacity = 4;
        map[index]->first->city->name = src;
        map[index]->first->city->cns = (Connection**)malloc(sizeof(Connection*)*4);
        map[index]->first->city->cns[0] = c;
        map[index]->first->city->id = *id_counter; //HERE
        (*id_counter)++;
        map[index]->first->nxt = NULL;
        source = map[index]->first->city;
    }else{
        while(nd->nxt != NULL){
            if(strcmp(nd->city->name,src) == 0){
                found = true;
                break;
            }
            nd = nd->nxt;
        }
        if(strcmp(nd->city->name,src) == 0) found = true;
        if(found){
            ext_connection_arr(nd->city);
            nd->city->cns[nd->city->size] = c;
            nd->city->size++;
            source = nd->city;
            free(src);
        }else{
            nd->nxt = (CityNode*)malloc(sizeof(CityNode));
            nd->nxt->city = (City*)malloc(sizeof(City));
            nd->nxt->city->size = 1;
            nd->nxt->city->capacity = 4;
            nd->nxt->city->name = src;
            nd->nxt->city->cns = (Connection**)malloc(sizeof(Connection*)*4);
            nd->nxt->city->cns[0] = c;
            nd->nxt->city->id = *id_counter; //HERE
            (*id_counter)++;
            nd->nxt->nxt = NULL;
            counter++;
            source = nd->nxt->city;
        }
    }
    index = hash(dst, mod);
    nd = map[index]->first;
    found = false;
    if(nd == NULL){
        map[index]->first = (CityNode*)malloc(sizeof(CityNode));
        map[index]->first->city = (City*)malloc(sizeof(City));
        if(bidirect) {
            map[index]->first->city->size = 1;
        } else {
            map[index]->first->city->size = 0;
        }
        map[index]->first->city->capacity = 4;
        map[index]->first->city->name = dst;
        map[index]->first->city->cns = (Connection**)malloc(sizeof(Connection*)*4);
        map[index]->first->city->id = *id_counter; //HERE
        (*id_counter)++;
        map[index]->first->nxt = NULL;
        if(bidirect){
            Connection* c2 = (Connection*)malloc(sizeof(Connection));
            c2->drt = c->drt;
            c2->dst = source;
            map[index]->first->city->cns[0] = c2;
        }
        c->dst = map[index]->first->city;
        return counter;
    }else{
        found = false;
        while(nd->nxt != NULL){
            if(strcmp(nd->city->name, dst) == 0){
                found = true;
                break;
            }
            nd = nd->nxt;
        }
        if(strcmp(nd->city->name,dst) == 0) found = true;
        if(!bidirect && found){
            c->dst = nd->city;
            free(dst);
            return counter;
        }else if(found){
            c->dst = nd->city;
            ext_connection_arr(nd->city);
            Connection* c2 = (Connection*)malloc(sizeof(Connection));
            c2->drt = c->drt;
            c2->dst = source;
            nd->city->cns[nd->city->size] = c2;
            nd->city->size++;
            free(dst);
            return counter;
        }
        nd->nxt = (CityNode*)malloc(sizeof(CityNode));
        nd->nxt->city = (City*)malloc(sizeof(City));
        if(bidirect) {
            nd->nxt->city->size = 1;
        }else{
            nd->nxt->city->size = 0;
        }
        nd->nxt->city->capacity = 4;
        nd->nxt->city->name = dst;
        nd->nxt->city->cns = (Connection**)malloc(sizeof(Connection*)*4);
        nd->nxt->city->id = *id_counter; //HERE
        (*id_counter)++;
        nd->nxt->nxt = NULL;
        if(bidirect){
            Connection* c2 = (Connection*)malloc(sizeof(Connection));
            c2->drt = c->drt;
            c2->dst = source;
            nd->nxt->city->cns[0] = c2;
        }
        c->dst = nd->nxt->city;
        counter++;
        return counter;
    }
}

void ext_connection_arr(City* city){
    if(city->size < city->capacity){
        return;
    }
    Connection** cns = (Connection**)malloc(sizeof(Connection*)*city->capacity*3/2);
    for(int i = 0; i < city->size; i++){
        cns[i] = city->cns[i];
    }
    free(city->cns);
    city->cns = cns;
    city->capacity = city->capacity * 3 / 2;
}

void trim_connection_arr(City* city){
    if(city->capacity == city->size || city->size == 0){
        return;
    }
    Connection** cns = (Connection**)malloc(sizeof(Connection*)*city->size);
    for(int i = 0; i < city->size; i++){
        cns[i] = city->cns[i];
    }
    free(city->cns);
    city->cns = cns;
    city->capacity = city->size;
}

City* lookup(CityList** map, char* name, int mod){
    int index = hash(name, mod);
    CityNode* nd = map[index]->first;
    if(nd == NULL) return NULL;
    while(strcmp(nd->city->name, name) != 0){
        nd = nd->nxt;
        if(nd == NULL){
            return NULL;
        }
    }
    return nd->city;
}

int shortest0(City* from, City* to, int limit){
    if (from == to) {
        return 0;
    }
    int sofar = -1;
    int d = 0;
    for(int i = 0; i < from->size; i++){
        if(from->cns[i]->drt <= limit){
            d = shortest0(from->cns[i]->dst, to, limit - from->cns[i]->drt);
            if (d >= 0 && ((sofar == -1 ) || (d + from->cns[i]->drt) < sofar)){
                sofar = d + from->cns[i]->drt;
            }
        }
    }
    return sofar;
}

int shortest1(City* from, City *to, int cities){
    City** path = (City**)malloc(sizeof(City*)*cities);
    path[0] = from;
    int k = 1;
    int rst = shortest1_rec(from, to, path, k);
    free(path);
    return rst;
}

int shortest1_rec(City* from, City* to, City** path, int k) {
    if (from == to) {
        return 0;
    }
    int sofar = -1;
    int d;
    bool visited;
    int l;
    for(int i = 0; i < from->size; i++){

        visited = false;
        for(int j = 0; j < k; j++){
            if(path[j] == from->cns[i]->dst){
                visited = true;
                break;
            }
        }
        if(visited) continue;
        path[k] = from->cns[i]->dst;
        d = shortest1_rec(from->cns[i]->dst, to, path, k+1);
        if (d >= 0 && ((sofar == -1 ) || (d + from->cns[i]->drt) < sofar)){
            sofar = d + from->cns[i]->drt;
        }
    }
    return sofar;
}

int shortest2(City* from, City *to, int cities){
    City** path = (City**)malloc(sizeof(City*)*cities);
    path[0] = from;
    int k = 1;
    int max = -1; 
    int rst = shortest2_rec(from, to, path, k, &max, 0);
    free(path);
    return rst;
}

int shortest2_rec(City* from, City* to, City** path, int k, int* max, int acc) {
    if (from == to) {
        return 0;
    }
    int sofar = -1;
    int d;
    bool visited;
    for(int i = 0; i < from->size; i++){

        visited = false;
        for(int j = 0; j < k; j++){
            if(path[j] == from->cns[i]->dst){
                visited = true;
                break;
            }
        }
        if(visited) continue;

        if(*max != -1 && *max <= acc + from->cns[i]->drt) continue;

        path[k] = from->cns[i]->dst;
        d = shortest2_rec(from->cns[i]->dst, to, path, k + 1, max, acc + from->cns[i]->drt);
        if (d >= 0 && ((sofar == -1 ) || (d + from->cns[i]->drt) < sofar)){
            sofar = d + from->cns[i]->drt;
            if(*max == -1 || sofar < *max){
                *max = acc + sofar;
            }
        }
    }
    return sofar;
}

ArrHeap* create_arrheap(int capacity) {
    ArrHeap *hp = (ArrHeap*)malloc(sizeof(ArrHeap));
    hp->paths = (Path*)malloc(sizeof(Path) * capacity);
    hp->size = 0;
    hp->capacity = capacity;
    return hp;
}

void free_arrheap(ArrHeap *hp) {
    free(hp->paths);
    free(hp);
}

void rise(ArrHeap *hp, int i) {
    while (i > 0) {
        int parent;
        if(i % 2 == 0){
            parent = (i - 2) / 2;
        }else{
            parent = (i - 1) / 2;
        }
        if (hp->paths[i].drt < hp->paths[parent].drt) {
            Path tmp = hp->paths[i];
            hp->paths[i] = hp->paths[parent];
            hp->paths[parent] = tmp;
            i = parent;
        } else {
            break;
        }
    }
}

void arr_add(ArrHeap *hp, Path path) {
    if (hp->size >= hp->capacity) {
        hp->capacity = (int)((hp->capacity + 1) * 1.5);
        hp->paths = (Path*)realloc(hp->paths, sizeof(Path) * hp->capacity); //realloc
    }
    hp->paths[hp->size] = path;
    rise(hp, hp->size);
    hp->size++;
}

int sink(ArrHeap *hp, int i) {
    int depth = 0;
    int index = i;
    while (true) {
        int left = (index * 2) + 1;
        int right = (index * 2) + 2;
        int smallest = index;

        if (left < hp->size && hp->paths[left].drt < hp->paths[smallest].drt) {
            smallest = left;
        }
        if (right < hp->size && hp->paths[right].drt < hp->paths[smallest].drt) {
            smallest = right;
        }
        if (smallest == index) break;

        Path tmp = hp->paths[index];
        hp->paths[index] = hp->paths[smallest];
        hp->paths[smallest] = tmp;
        index = smallest;
        depth++;
    }
    return depth;
}

Path arr_dequeue(ArrHeap *hp) {
    if (hp->size == 0){
        printf("Cannot dequeue any further\n");
        Path p = {0}; 
        return p;
    }
    Path val = hp->paths[0];
    hp->size--;
    hp->paths[0] = hp->paths[hp->size];
    sink(hp, 0);
    return val;
}

int arr_push(ArrHeap *hp, int incr) {
    if (hp->size == 0){
        return 0;
    }
    hp->paths[0].drt += incr;
    return sink(hp, 0);
}

int shortest3(City* from, City* to, int cities){
    Path* done = (Path*)malloc(sizeof(Path)*cities);
    Path first;
    first.to = from;
    first.from = NULL;
    first.drt = 0;
    for(int i = 1; i < cities; i++){
        done[i].to = NULL;
        done[i].from = NULL;
        done[i].drt = 0;
    }
    ArrHeap* q = create_arrheap(cities); //More might be needed
    arr_add(q, first);
    int rst = shortest3_rec(from, to, done, q);
    free(done);
    free_arrheap(q);
    return rst;
}

int shortest3_rec(City* from, City* to, Path* done, ArrHeap* q){
    int done_counter = 1; //from
    while(q->size > 0){
        Path path = arr_dequeue(q);
        
        if(path.to == to){
            printf("done paths: %d\n", done_counter);
            return path.drt;
        }

        for(int i = 0; i < path.to->size; i++){
            if(done[path.to->cns[i]->dst->id].to != NULL) continue;
            Path newp;
            newp.to = path.to->cns[i]->dst;
            newp.from = path.to;
            newp.drt = path.drt + path.to->cns[i]->drt;
            arr_add(q, newp);
        }
        done[path.to->id] = path;
        done_counter++;
    }
    printf("done paths: %d\n", done_counter);
    return -1;
}