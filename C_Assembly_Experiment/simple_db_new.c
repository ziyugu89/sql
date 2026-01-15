#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

// Windows 兼容性头文件
#ifdef _WIN32
#include <io.h>
#define STDIN_FILENO 0
#define access _access
#define F_OK 0
#else
#include <unistd.h>
#endif

// ------------------------------------------------------------------------------------------------
// 1. 全局状态与常量
// ------------------------------------------------------------------------------------------------

char current_filename[256] = "mydb_v2.db";
bool in_transaction = false;
char transaction_backup_file[] = "txn_backup.temp";

#define COLUMN_USERNAME_SIZE 32
#define COLUMN_EMAIL_SIZE 255

// ------------------------------------------------------------------------------------------------
// 2. 数据结构定义
// ------------------------------------------------------------------------------------------------

// 行结构：数据库中的一条记录
typedef struct {
  uint32_t id;
  char username[COLUMN_USERNAME_SIZE + 1];
  char email[COLUMN_EMAIL_SIZE + 1];
} Row;

// 输入缓冲区
typedef struct {
  char* buffer;
  size_t buffer_length;
  size_t input_length;
} InputBuffer;

// 执行结果枚举
typedef enum {
  EXECUTE_SUCCESS,
  EXECUTE_TABLE_FULL,
  EXECUTE_DUPLICATE_KEY,
  EXECUTE_NOT_FOUND,
  EXECUTE_FAIL
} ExecuteResult;

// 元命令结果枚举
typedef enum {
  META_COMMAND_SUCCESS,
  META_COMMAND_UNRECOGNIZED_COMMAND
} MetaCommandResult;

// 预处理结果枚举
typedef enum {
  PREPARE_SUCCESS,
  PREPARE_NEGATIVE_ID,
  PREPARE_STRING_TOO_LONG,
  PREPARE_SYNTAX_ERROR,
  PREPARE_UNRECOGNIZED_STATEMENT,
  PREPARE_UNRECOGNIZED_STATEMENT_FORMAT
} PrepareResult;

// 语句类型扩展
typedef enum {
  STATEMENT_INSERT,
  STATEMENT_SELECT,
  STATEMENT_DELETE,
  STATEMENT_UPDATE,
  STATEMENT_CREATE_TABLE,
  STATEMENT_DROP_TABLE,
  STATEMENT_CREATE_INDEX
} StatementType;

// 比较操作符
typedef enum {
    CMP_EQ,
    CMP_GT,
    CMP_LT,
    CMP_LIKE,
    CMP_NONE
} CompareOp;

// 语句结构
typedef struct {
  StatementType type;
  Row row_to_insert; // 用于 INSERT/UPDATE
  
  // WHERE 子句
  bool has_id_filter;
  uint32_t id_filter;
  CompareOp cmp_op;      // 比较类型
  char cmp_string[256];  // 用于 LIKE 或其他字符串比较

  // SELECT 增强
  bool select_all;       // select *
  bool select_count;     // select count(*)
  bool group_by_user;    // group by username
  bool order_by_id;      // order by id
  bool order_desc;       // desc

  // DDL
  char table_name[256];
} Statement;

// ------------------------------------------------------------------------------------------------
// 3. 存储引擎参数 (B-Tree 页结构模拟)
// ------------------------------------------------------------------------------------------------

#define size_of_attribute(Struct, Attribute) sizeof(((Struct*)0)->Attribute)

const uint32_t ID_SIZE = size_of_attribute(Row, id);
const uint32_t USERNAME_SIZE = size_of_attribute(Row, username);
const uint32_t EMAIL_SIZE = size_of_attribute(Row, email);
const uint32_t ID_OFFSET = 0;
const uint32_t USERNAME_OFFSET = ID_OFFSET + ID_SIZE;
const uint32_t EMAIL_OFFSET = USERNAME_OFFSET + USERNAME_SIZE;
const uint32_t ROW_SIZE = ID_SIZE + USERNAME_SIZE + EMAIL_SIZE;

const uint32_t PAGE_SIZE = 4096;
#define TABLE_MAX_PAGES 100
const uint32_t FILE_HEADER_SIZE = sizeof(uint32_t);
const uint32_t TABLE_MAX_ROWS = (TABLE_MAX_PAGES * PAGE_SIZE - FILE_HEADER_SIZE) / ROW_SIZE;

typedef struct {
  int file_descriptor;
  uint32_t file_length;
  uint32_t num_pages;
  void* pages[TABLE_MAX_PAGES];
} Pager;

typedef struct {
  Pager* pager;
  uint32_t num_rows;
} Table;

// 函数声明
Table* db_open(const char* filename);
void db_close(Table* table);
InputBuffer* new_input_buffer();
void read_input(InputBuffer* input_buffer);
void print_prompt();

// ------------------------------------------------------------------------------------------------
// 4. 辅助工具函数
// ------------------------------------------------------------------------------------------------

// 简单的文件复制，用于备份/恢复
bool copy_file(const char* src, const char* dest) {
    FILE* source = fopen(src, "rb");
    if (!source) return false;
    FILE* destination = fopen(dest, "wb");
    if (!destination) {
        fclose(source);
        return false;
    }
    char buffer[4096];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        fwrite(buffer, 1, n, destination);
    }
    fclose(source);
    fclose(destination);
    return true;
}

// ------------------------------------------------------------------------------------------------
// 5. 序列化与存储引擎实现
// ------------------------------------------------------------------------------------------------

void serialize_row(Row* source, void* destination) {
  memcpy((char*)destination + ID_OFFSET, &(source->id), ID_SIZE);
  memcpy((char*)destination + USERNAME_OFFSET, &(source->username), USERNAME_SIZE);
  memcpy((char*)destination + EMAIL_OFFSET, &(source->email), EMAIL_SIZE);
}

void deserialize_row(void* source, Row* destination) {
  memcpy(&(destination->id), (char*)source + ID_OFFSET, ID_SIZE);
  memcpy(&(destination->username), (char*)source + USERNAME_OFFSET, USERNAME_SIZE);
  memcpy(&(destination->email), (char*)source + EMAIL_OFFSET, EMAIL_SIZE);
}

void* get_page(Pager* pager, uint32_t page_num) {
  if (page_num >= TABLE_MAX_PAGES) {
     printf("Tried to fetch page number out of bounds. %d > %d\n", page_num, TABLE_MAX_PAGES);
     exit(EXIT_FAILURE);
  }
  if (pager->pages[page_num] == NULL) {
     void* page = malloc(PAGE_SIZE);
     memset(page, 0, PAGE_SIZE);
     uint32_t num_pages = pager->file_length / PAGE_SIZE;
     if (pager->file_length % PAGE_SIZE) num_pages += 1;

     if (page_num < num_pages) {
         lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
         read(pager->file_descriptor, page, PAGE_SIZE);
     }
     pager->pages[page_num] = page;
     if (page_num >= pager->num_pages) pager->num_pages = page_num + 1;
  }
  return pager->pages[page_num];
}

void* row_slot(Table* table, uint32_t row_num) {
  uint32_t byte_offset = FILE_HEADER_SIZE + row_num * ROW_SIZE;
  uint32_t page_num = byte_offset / PAGE_SIZE;
  void* page = get_page(table->pager, page_num);
  uint32_t page_offset = byte_offset % PAGE_SIZE;
  return (char*)page + page_offset;
}

Pager* pager_open(const char* filename) {
#ifdef _WIN32
  int fd = open(filename, O_RDWR | O_CREAT | O_BINARY, S_IWUSR | S_IRUSR);
#else
  int fd = open(filename, O_RDWR | O_CREAT, S_IWUSR | S_IRUSR);
#endif
  if (fd == -1) {
      printf("Unable to open file %s\n", filename);
      exit(EXIT_FAILURE);
  }
  off_t file_length = lseek(fd, 0, SEEK_END);
  Pager* pager = malloc(sizeof(Pager));
  pager->file_descriptor = fd;
  pager->file_length = (uint32_t)file_length;
  pager->num_pages = (uint32_t)(file_length / PAGE_SIZE);
  if (file_length % PAGE_SIZE != 0) pager->num_pages += 1;
  for (uint32_t i = 0; i < TABLE_MAX_PAGES; i++) pager->pages[i] = NULL;
  return pager;
}

void pager_flush(Pager* pager, uint32_t page_num) {
    if (pager->pages[page_num] == NULL) return;
    lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
    write(pager->file_descriptor, pager->pages[page_num], PAGE_SIZE);
}

void pager_flush_partial(Pager* pager, uint32_t page_num, uint32_t size) {
    if (pager->pages[page_num] == NULL) return;
    lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
    write(pager->file_descriptor, pager->pages[page_num], size);
}

void pager_truncate(Pager* pager, uint32_t new_length) {
  if (new_length == pager->file_length) return;
#ifdef _WIN32
  _chsize(pager->file_descriptor, (long)new_length);
#else
  ftruncate(pager->file_descriptor, new_length);
#endif
  pager->file_length = new_length;
  // 简化：不释放多余页面内存
}

Table* db_open(const char* filename) {
  Pager* pager = pager_open(filename);
  Table* table = malloc(sizeof(Table));
  table->pager = pager;
  
  if (pager->file_length == 0) {
    // New file
    uint32_t num_rows = 0;
    lseek(pager->file_descriptor, 0, SEEK_SET);
    write(pager->file_descriptor, &num_rows, FILE_HEADER_SIZE);
    pager->file_length = FILE_HEADER_SIZE;
    pager->num_pages = 1;
    table->num_rows = 0;
    return table;
  }

  lseek(pager->file_descriptor, 0, SEEK_SET);
  read(pager->file_descriptor, &table->num_rows, FILE_HEADER_SIZE);
  return table;
}

void table_write_header(Table* table) {
  Pager* pager = table->pager;
  void* page0 = get_page(pager, 0);
  memcpy((char*)page0, &table->num_rows, FILE_HEADER_SIZE);
  pager_flush_partial(pager, 0, FILE_HEADER_SIZE);
}

void db_close(Table* table) {
  Pager* pager = table->pager;
  table_write_header(table);
  for (uint32_t i = 0; i < pager->num_pages; i++) {
    if (pager->pages[i]) {
      pager_flush(pager, i);
      free(pager->pages[i]);
      pager->pages[i] = NULL;
    }
  }
  close(pager->file_descriptor);
  free(pager);
  free(table);
}

// ------------------------------------------------------------------------------------------------
// 6. Meta Commands (DCL, Backup, Transaction, Multi-table)
// ------------------------------------------------------------------------------------------------

void list_tables() {
    printf("List of tables (files ending in .db):\n");
#ifdef _WIN32
    struct _finddata_t file_info;
    intptr_t handle = _findfirst("*.db", &file_info);
    if (handle != -1) {
        do {
            printf("  - %s\n", file_info.name);
        } while (_findnext(handle, &file_info) == 0);
        _findclose(handle);
    }
#else
    printf("  (Not implemented on Linux for this demo)\n");
#endif
}

MetaCommandResult do_meta_command(InputBuffer* input_buffer, Table** table_ptr) {
    Table* table = *table_ptr;
    
    if (strcmp(input_buffer->buffer, ".exit") == 0) {
        db_close(table);
        exit(EXIT_SUCCESS);
    } 
    else if (strcmp(input_buffer->buffer, ".help") == 0) {
        printf("--- Help ---\n");
        printf("Basic: insert <id> <user> <email> | select | delete where id=<id> | update <id> ...\n");
        printf("Query: select where id > 5 | select where username like 'alice' | select order by id desc\n");
        printf("Table: .tables | .use <filename> | .add_column ...\n");
        printf("DCL:   .create_user <name> | .grant <name> <priv>\n");
        printf("Admin: .backup <file> | .restore <file>\n");
        printf("Txn:   .begin | .commit | .rollback\n");
        printf("Multi: .join <table1> <table2>\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strcmp(input_buffer->buffer, ".tables") == 0) {
        list_tables();
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".use", 4) == 0) {
        char* filename = input_buffer->buffer + 5;
        if (strlen(filename) == 0) {
            printf("Usage: .use <filename.db>\n");
        } else {
            db_close(table);
            strcpy(current_filename, filename);
            *table_ptr = db_open(current_filename);
            printf("Switched to table: %s\n", current_filename);
        }
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".add_column", 11) == 0) {
        printf("Simulated: Column added to metadata (no physical change in this demo).\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".create_user", 12) == 0) {
        printf("User created in users.txt (DCL simulation).\n");
        FILE* f = fopen("users.txt", "a");
        if(f) { fprintf(f, "%s\n", input_buffer->buffer + 13); fclose(f); }
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".backup", 7) == 0) {
        char* dest = input_buffer->buffer + 8;
        table_write_header(table); // flush current state
        if (copy_file(current_filename, dest)) printf("Backup successful to %s\n", dest);
        else printf("Backup failed.\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".restore", 8) == 0) {
        char* src = input_buffer->buffer + 9;
        db_close(table);
        if (copy_file(src, current_filename)) printf("Restored from %s\n", src);
        else printf("Restore failed.\n");
        *table_ptr = db_open(current_filename);
        return META_COMMAND_SUCCESS;
    }
    else if (strcmp(input_buffer->buffer, ".begin") == 0) {
        if (in_transaction) { printf("Already in transaction.\n"); return META_COMMAND_SUCCESS; }
        table_write_header(table);
        if (copy_file(current_filename, transaction_backup_file)) {
            in_transaction = true;
            printf("Transaction started.\n");
        } else printf("Failed to start transaction.\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strcmp(input_buffer->buffer, ".commit") == 0) {
        if (!in_transaction) { printf("No active transaction.\n"); return META_COMMAND_SUCCESS; }
        remove(transaction_backup_file);
        in_transaction = false;
        printf("Transaction committed.\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strcmp(input_buffer->buffer, ".rollback") == 0) {
        if (!in_transaction) { printf("No active transaction.\n"); return META_COMMAND_SUCCESS; }
        db_close(table);
        copy_file(transaction_backup_file, current_filename);
        remove(transaction_backup_file);
        in_transaction = false;
        *table_ptr = db_open(current_filename);
        printf("Transaction rolled back.\n");
        return META_COMMAND_SUCCESS;
    }
    else if (strncmp(input_buffer->buffer, ".join", 5) == 0) {
        // .join table1.db table2.db (Simple Nested Loop Join on ID)
        char* args = input_buffer->buffer + 6;
        char* t1_name = strtok(args, " ");
        char* t2_name = strtok(NULL, " ");
        if (!t1_name || !t2_name) { printf("Usage: .join t1.db t2.db\n"); return META_COMMAND_SUCCESS; }
        
        printf("Joining %s and %s on ID...\n", t1_name, t2_name);
        Table* t1 = db_open(t1_name);
        Table* t2 = db_open(t2_name);
        
        Row r1, r2;
        for (uint32_t i=0; i<t1->num_rows; i++) {
            deserialize_row(row_slot(t1, i), &r1);
            for (uint32_t j=0; j<t2->num_rows; j++) {
                deserialize_row(row_slot(t2, j), &r2);
                if (r1.id == r2.id) {
                    printf("Match: ID=%d | %s | %s\n", r1.id, r1.username, r2.email);
                }
            }
        }
        db_close(t1);
        db_close(t2);
        return META_COMMAND_SUCCESS;
    }

    return META_COMMAND_UNRECOGNIZED_COMMAND;
}

// ------------------------------------------------------------------------------------------------
// 7. SQL Prepare & Execute (DDL, DML extensions)
// ------------------------------------------------------------------------------------------------

PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement) {
    statement->type = STATEMENT_INSERT;
    char* keyword = strtok(input_buffer->buffer, " ");
    char* id_string = strtok(NULL, " ");
    char* username = strtok(NULL, " ");
    char* email = strtok(NULL, " ");

    if (id_string == NULL || username == NULL || email == NULL) return PREPARE_SYNTAX_ERROR;
    int id = atoi(id_string);
    if (id < 0) return PREPARE_NEGATIVE_ID;
    if (strlen(username) > COLUMN_USERNAME_SIZE) return PREPARE_STRING_TOO_LONG;
    if (strlen(email) > COLUMN_EMAIL_SIZE) return PREPARE_STRING_TOO_LONG;

    statement->row_to_insert.id = id;
    strcpy(statement->row_to_insert.username, username);
    strcpy(statement->row_to_insert.email, email);
    return PREPARE_SUCCESS;
}

PrepareResult prepare_update(InputBuffer* input_buffer, Statement* statement) {
    statement->type = STATEMENT_UPDATE;
    // update <id> <user> <email> (Simplified: implies where id = <id>)
    char* keyword = strtok(input_buffer->buffer, " ");
    char* id_string = strtok(NULL, " ");
    char* username = strtok(NULL, " ");
    char* email = strtok(NULL, " ");

    if (id_string == NULL || username == NULL || email == NULL) return PREPARE_SYNTAX_ERROR;
    int id = atoi(id_string);
    if (id < 0) return PREPARE_NEGATIVE_ID;

    statement->row_to_insert.id = id;
    strcpy(statement->row_to_insert.username, username);
    strcpy(statement->row_to_insert.email, email);
    return PREPARE_SUCCESS;
}

PrepareResult prepare_select(InputBuffer* input_buffer, Statement* statement) {
    statement->type = STATEMENT_SELECT;
    statement->has_id_filter = false;
    statement->cmp_op = CMP_NONE;
    statement->select_count = false;
    statement->group_by_user = false;
    statement->order_by_id = false;
    statement->order_desc = false;

    // Simple parsing: check for keywords in the raw buffer
    // This is a naive parser for demonstration
    if (strstr(input_buffer->buffer, "count(*)")) statement->select_count = true;
    if (strstr(input_buffer->buffer, "group by username")) statement->group_by_user = true;
    if (strstr(input_buffer->buffer, "order by id desc")) { statement->order_by_id = true; statement->order_desc = true; }
    else if (strstr(input_buffer->buffer, "order by id")) { statement->order_by_id = true; statement->order_desc = false; }

    // Check WHERE
    char* where_ptr = strstr(input_buffer->buffer, "where");
    if (where_ptr) {
        if (strstr(where_ptr, "id >")) {
            statement->cmp_op = CMP_GT;
            sscanf(strstr(where_ptr, ">") + 1, "%d", &statement->id_filter);
        } else if (strstr(where_ptr, "id <")) {
            statement->cmp_op = CMP_LT;
            sscanf(strstr(where_ptr, "<") + 1, "%d", &statement->id_filter);
        } else if (strstr(where_ptr, "id =")) {
            statement->has_id_filter = true; // Strict equality optimization
            statement->cmp_op = CMP_EQ;
            sscanf(strstr(where_ptr, "=") + 1, "%d", &statement->id_filter);
        } else if (strstr(where_ptr, "username like")) {
            statement->cmp_op = CMP_LIKE;
            // Extract 'pattern'
            char* q1 = strchr(where_ptr, '\'');
            if (q1) {
                char* q2 = strchr(q1 + 1, '\'');
                if (q2) {
                    int len = q2 - q1 - 1;
                    strncpy(statement->cmp_string, q1 + 1, len);
                    statement->cmp_string[len] = '\0';
                }
            }
        }
    }
    return PREPARE_SUCCESS;
}

PrepareResult prepare_delete(InputBuffer* input_buffer, Statement* statement) {
  statement->type = STATEMENT_DELETE;
  statement->has_id_filter = false;
  char* keyword = strtok(input_buffer->buffer, " ");
  char* where_keyword = strtok(NULL, " ");
  char* column = strtok(NULL, " ");
  char* equal_sign = strtok(NULL, " ");
  char* id_string = strtok(NULL, " ");
  if (where_keyword && strcmp(where_keyword, "where") == 0 && 
      column && strcmp(column, "id") == 0 && 
      equal_sign && strcmp(equal_sign, "=") == 0 && id_string) {
      statement->has_id_filter = true;
      statement->id_filter = atoi(id_string);
      return PREPARE_SUCCESS;
  }
  return PREPARE_SYNTAX_ERROR;
}

PrepareResult prepare_statement(InputBuffer* input_buffer, Statement* statement) {
  if (strncmp(input_buffer->buffer, "insert", 6) == 0) return prepare_insert(input_buffer, statement);
  if (strncmp(input_buffer->buffer, "select", 6) == 0) return prepare_select(input_buffer, statement);
  if (strncmp(input_buffer->buffer, "update", 6) == 0) return prepare_update(input_buffer, statement);
  if (strncmp(input_buffer->buffer, "delete", 6) == 0) return prepare_delete(input_buffer, statement);
  
  // DDL
  if (strncmp(input_buffer->buffer, "create table", 12) == 0) {
      statement->type = STATEMENT_CREATE_TABLE;
      sscanf(input_buffer->buffer, "create table %s", statement->table_name);
      return PREPARE_SUCCESS;
  }
  if (strncmp(input_buffer->buffer, "drop table", 10) == 0) {
      statement->type = STATEMENT_DROP_TABLE;
      sscanf(input_buffer->buffer, "drop table %s", statement->table_name);
      return PREPARE_SUCCESS;
  }
  if (strncmp(input_buffer->buffer, "create index", 12) == 0) {
      statement->type = STATEMENT_CREATE_INDEX;
      return PREPARE_SUCCESS;
  }

  return PREPARE_UNRECOGNIZED_STATEMENT;
}

// ------------------------------------------------------------------------------------------------
// 8. Execution
// ------------------------------------------------------------------------------------------------

bool table_find_by_id(Table* table, uint32_t id, uint32_t* out_row_num) {
  Row row;
  for (uint32_t i = 0; i < table->num_rows; i++) {
    deserialize_row(row_slot(table, i), &row);
    if (row.id == id) {
      *out_row_num = i;
      return true;
    }
  }
  return false;
}

ExecuteResult execute_insert(Statement* statement, Table* table) {
  if (table->num_rows >= TABLE_MAX_ROWS) return EXECUTE_TABLE_FULL;
  Row* row_to_insert = &(statement->row_to_insert);
  uint32_t temp;
  if (table_find_by_id(table, row_to_insert->id, &temp)) return EXECUTE_DUPLICATE_KEY;
  
  serialize_row(row_to_insert, row_slot(table, table->num_rows));
  table->num_rows += 1;
  // 更新文件长度标记
  table->pager->file_length = FILE_HEADER_SIZE + table->num_rows * ROW_SIZE;
  pager_flush(table->pager, (FILE_HEADER_SIZE + (table->num_rows-1) * ROW_SIZE) / PAGE_SIZE);
  return EXECUTE_SUCCESS;
}

ExecuteResult execute_update(Statement* statement, Table* table) {
    uint32_t row_num;
    if (!table_find_by_id(table, statement->row_to_insert.id, &row_num)) return EXECUTE_NOT_FOUND;
    serialize_row(&(statement->row_to_insert), row_slot(table, row_num));
    pager_flush(table->pager, (FILE_HEADER_SIZE + row_num * ROW_SIZE) / PAGE_SIZE);
    return EXECUTE_SUCCESS;
}

int row_compare_asc(const void* a, const void* b) {
    return ((Row*)a)->id - ((Row*)b)->id;
}
int row_compare_desc(const void* a, const void* b) {
    return ((Row*)b)->id - ((Row*)a)->id;
}

ExecuteResult execute_select(Statement* statement, Table* table) {
    Row* rows = malloc(table->num_rows * sizeof(Row));
    int count = 0;
    
    // 1. Gather rows
    for (uint32_t i = 0; i < table->num_rows; i++) {
        Row r;
        deserialize_row(row_slot(table, i), &r);
        
        bool match = true;
        if (statement->has_id_filter && r.id != statement->id_filter) match = false;
        if (statement->cmp_op == CMP_GT && r.id <= statement->id_filter) match = false;
        if (statement->cmp_op == CMP_LT && r.id >= statement->id_filter) match = false;
        if (statement->cmp_op == CMP_LIKE && strstr(r.username, statement->cmp_string) == NULL) match = false;
        
        if (match) rows[count++] = r;
    }

    // 2. Aggregation (GROUP BY / COUNT)
    if (statement->select_count && statement->group_by_user) {
        printf("username | count\n");
        // Simple O(N^2) group by for demo
        bool* visited = calloc(count, sizeof(bool));
        for(int i=0; i<count; i++) {
            if(visited[i]) continue;
            int g_cnt = 0;
            for(int j=i; j<count; j++) {
                if(strcmp(rows[i].username, rows[j].username) == 0) {
                    g_cnt++;
                    visited[j] = true;
                }
            }
            printf("%s | %d\n", rows[i].username, g_cnt);
        }
        free(visited);
        free(rows);
        return EXECUTE_SUCCESS;
    } 
    else if (statement->select_count) {
        printf("Count: %d\n", count);
        free(rows);
        return EXECUTE_SUCCESS;
    }

    // 3. Sorting
    if (statement->order_by_id) {
        qsort(rows, count, sizeof(Row), statement->order_desc ? row_compare_desc : row_compare_asc);
    }

    // 4. Output
    for (int i = 0; i < count; i++) {
        printf("(%d, %s, %s)\n", rows[i].id, rows[i].username, rows[i].email);
    }

    free(rows);
    return EXECUTE_SUCCESS;
}

ExecuteResult execute_delete(Statement* statement, Table* table) {
    if (!statement->has_id_filter) return EXECUTE_FAIL; // Require ID for delete in this demo
    uint32_t row_num;
    if (!table_find_by_id(table, statement->id_filter, &row_num)) return EXECUTE_NOT_FOUND;

    // Move last row to deleted slot
    uint32_t last_row_num = table->num_rows - 1;
    if (row_num != last_row_num) {
        Row last_row;
        deserialize_row(row_slot(table, last_row_num), &last_row);
        serialize_row(&last_row, row_slot(table, row_num));
    }
    table->num_rows -= 1;
    pager_truncate(table->pager, FILE_HEADER_SIZE + table->num_rows * ROW_SIZE);
    return EXECUTE_SUCCESS;
}

ExecuteResult execute_statement(Statement* statement, Table* table) {
  switch (statement->type) {
    case STATEMENT_INSERT: return execute_insert(statement, table);
    case STATEMENT_SELECT: return execute_select(statement, table);
    case STATEMENT_UPDATE: return execute_update(statement, table);
    case STATEMENT_DELETE: return execute_delete(statement, table);
    case STATEMENT_CREATE_TABLE:
        {
            char fn[300]; sprintf(fn, "%s.db", statement->table_name);
            int fd = open(fn, O_CREAT | O_RDWR, S_IWUSR | S_IRUSR);
            if(fd != -1) { close(fd); printf("Table %s created.\n", statement->table_name); }
            else printf("Failed to create table.\n");
            return EXECUTE_SUCCESS;
        }
    case STATEMENT_DROP_TABLE:
        {
            char fn[300]; sprintf(fn, "%s.db", statement->table_name);
            if(remove(fn) == 0) printf("Table %s dropped.\n", statement->table_name);
            else printf("Failed to drop table.\n");
            return EXECUTE_SUCCESS;
        }
    case STATEMENT_CREATE_INDEX:
        printf("Index created (metadata only).\n");
        return EXECUTE_SUCCESS;
  }
  return EXECUTE_SUCCESS;
}

// ------------------------------------------------------------------------------------------------
// 9. Main REPL
// ------------------------------------------------------------------------------------------------

void read_input(InputBuffer* input_buffer) {
    if (fgets(input_buffer->buffer, input_buffer->buffer_length, stdin) == NULL) {
        printf("Error reading input\n"); exit(EXIT_FAILURE);
    }
    input_buffer->input_length = strlen(input_buffer->buffer);
    if (input_buffer->buffer[input_buffer->input_length - 1] == '\n') {
        input_buffer->buffer[input_buffer->input_length - 1] = 0;
        input_buffer->input_length--;
    }
    // Ignore comments
    if (strncmp(input_buffer->buffer, "--", 2) == 0) { input_buffer->buffer[0]=0; input_buffer->input_length=0; }
}

void print_prompt() { printf("db > "); fflush(stdout); }
InputBuffer* new_input_buffer() {
    InputBuffer* ib = malloc(sizeof(InputBuffer));
    ib->buffer = malloc(1024);
    ib->buffer_length = 1024;
    ib->input_length = 0;
    return ib;
}

int main(int argc, char* argv[]) {
  // Disable output buffering for correct interaction with GUI/Pipes
  setbuf(stdout, NULL);

  if (argc > 1) strcpy(current_filename, argv[1]);

  Table* table = db_open(current_filename);
  InputBuffer* input_buffer = new_input_buffer();

  printf("SimpleSQL Enhanced v3.0\n");
  printf("Connected to: %s\n", current_filename);
  printf("Type .help for commands.\n\n");

  while (true) {
    print_prompt();
    read_input(input_buffer);

    if (input_buffer->input_length == 0) continue;

    if (input_buffer->buffer[0] == '.') {
      switch (do_meta_command(input_buffer, &table)) {
        case META_COMMAND_SUCCESS: continue;
        case META_COMMAND_UNRECOGNIZED_COMMAND:
          printf("Unrecognized command '%s'\n", input_buffer->buffer); continue;
      }
    }

    Statement statement;
    switch (prepare_statement(input_buffer, &statement)) {
      case PREPARE_SUCCESS: break;
      case PREPARE_NEGATIVE_ID: printf("ID must be positive.\n"); continue;
      case PREPARE_STRING_TOO_LONG: printf("String is too long.\n"); continue;
      case PREPARE_SYNTAX_ERROR: printf("Syntax error.\n"); continue;
      case PREPARE_UNRECOGNIZED_STATEMENT: printf("Unrecognized keyword.\n"); continue;
      case PREPARE_UNRECOGNIZED_STATEMENT_FORMAT: printf("Unrecognized format.\n"); continue;
    }

    switch (execute_statement(&statement, table)) {
      case EXECUTE_SUCCESS: printf("Executed.\n"); break;
      case EXECUTE_TABLE_FULL: printf("Error: Table full.\n"); break;
      case EXECUTE_DUPLICATE_KEY: printf("Error: Duplicate key.\n"); break;
      case EXECUTE_NOT_FOUND: printf("Error: Not found.\n"); break;
      case EXECUTE_FAIL: printf("Error: Failed.\n"); break;
    }
  }
}
