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
#else
#include <unistd.h>
#endif

// ------------------------------------------------------------------------------------------------
// 1. 数据结构与常量定义
// ------------------------------------------------------------------------------------------------

#define COLUMN_USERNAME_SIZE 32
#define COLUMN_EMAIL_SIZE 255

// 行结构：数据库中的一条记录
typedef struct {
  uint32_t id;
  char username[COLUMN_USERNAME_SIZE + 1];
  char email[COLUMN_EMAIL_SIZE + 1];
} Row;

// 输入缓冲区：用于存储用户输入的命令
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
  EXECUTE_NOT_FOUND
} ExecuteResult;

// 元命令结果枚举（如 .exit）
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

// 语句类型
typedef enum {
  STATEMENT_INSERT,
  STATEMENT_SELECT,
  STATEMENT_DELETE
} StatementType;

// 语句结构：包含类型和相关数据
typedef struct {
  StatementType type;
  Row row_to_insert; // 仅用于 INSERT
  bool has_id_filter;
  uint32_t id_filter;
} Statement;

// ------------------------------------------------------------------------------------------------
// 2. 存储引擎参数与结构 (仿 B-Tree 页面结构)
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

// 分页器：管理文件读写和内存页面缓存
typedef struct {
  int file_descriptor;
  uint32_t file_length;
  uint32_t num_pages;
  void* pages[TABLE_MAX_PAGES];
} Pager;

// 表结构：指向分页器和行数信息
typedef struct {
  Pager* pager;
  uint32_t num_rows;
} Table;

// ------------------------------------------------------------------------------------------------
// 3. 辅助函数：输入与初始化
// ------------------------------------------------------------------------------------------------

void print_prompt() { 
  printf("db > "); 
  fflush(stdout);
}

void read_input(InputBuffer* input_buffer) {
  if (fgets(input_buffer->buffer, input_buffer->buffer_length, stdin) == NULL) {
     printf("Error reading input\n");
     exit(EXIT_FAILURE);
  }
  
  input_buffer->input_length = strlen(input_buffer->buffer);
  // 去除换行符
  if (input_buffer->input_length > 0 && input_buffer->buffer[input_buffer->input_length - 1] == '\n') {
    input_buffer->buffer[input_buffer->input_length - 1] = 0;
    input_buffer->input_length--;
  }
  if (input_buffer->input_length > 0 && input_buffer->buffer[input_buffer->input_length - 1] == '\r') {
    input_buffer->buffer[input_buffer->input_length - 1] = 0;
    input_buffer->input_length--;
  }

  // 跳过以 '--' 开头的注释行
  if (strncmp(input_buffer->buffer, "--", 2) == 0) {
      input_buffer->buffer[0] = 0;
      input_buffer->input_length = 0;
  }
}

InputBuffer* new_input_buffer() {
  InputBuffer* input_buffer = (InputBuffer*)malloc(sizeof(InputBuffer));
  input_buffer->buffer = (char*)malloc(1024);
  input_buffer->buffer_length = 1024;
  input_buffer->input_length = 0;
  return input_buffer;
}

void close_input_buffer(InputBuffer* input_buffer) {
    free(input_buffer->buffer);
    free(input_buffer);
}

// ------------------------------------------------------------------------------------------------
// 4. 序列化逻辑：内存对象 <-> 二进制页面数据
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

// ------------------------------------------------------------------------------------------------
// 5. 存储引擎实现：分页与文件IO
// ------------------------------------------------------------------------------------------------

void* get_page(Pager* pager, uint32_t page_num) {
  if (page_num >= TABLE_MAX_PAGES) {
     printf("Tried to fetch page number out of bounds. %d > %d\n", page_num, TABLE_MAX_PAGES);
     exit(EXIT_FAILURE);
  }

  if (pager->pages[page_num] == NULL) {
     // 缓存未命中，分配内存并从文件加载
     void* page = malloc(PAGE_SIZE);
     memset(page, 0, PAGE_SIZE);
     uint32_t num_pages = pager->file_length / PAGE_SIZE;

     // 处理文件末尾的不完整页面
     if (pager->file_length % PAGE_SIZE) {
         num_pages += 1;
     }

     if (page_num < num_pages) {
         lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
         int bytes_read = read(pager->file_descriptor, page, PAGE_SIZE);
         if (bytes_read == -1) {
             printf("Error reading file: %d\n", errno);
             exit(EXIT_FAILURE);
         }
     }

     pager->pages[page_num] = page;
     
     if (page_num >= pager->num_pages) {
         pager->num_pages = page_num + 1;
     }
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
  // Windows下注意使用 O_BINARY 如果需要，但文本模式通常也可以，这里使用标准标志
  // O_RDWR: 读写, O_CREAT: 不存在则创建
  // S_IWUSR | S_IRUSR: 用户读写权限
#ifdef _WIN32
  int fd = open(filename, O_RDWR | O_CREAT | O_BINARY, S_IWUSR | S_IRUSR);
#else
  int fd = open(filename, O_RDWR | O_CREAT, S_IWUSR | S_IRUSR);
#endif

  if (fd == -1) {
      printf("Unable to open file\n");
      exit(EXIT_FAILURE);
  }

  off_t file_length = lseek(fd, 0, SEEK_END);

  Pager* pager = malloc(sizeof(Pager));
  pager->file_descriptor = fd;
  pager->file_length = (uint32_t)file_length;
  pager->num_pages = (uint32_t)(file_length / PAGE_SIZE);
  if (file_length % PAGE_SIZE != 0) {
      pager->num_pages += 1;
  }

  for (uint32_t i = 0; i < TABLE_MAX_PAGES; i++) {
      pager->pages[i] = NULL;
  }

  return pager;
}

void pager_flush(Pager* pager, uint32_t page_num) {
    if (page_num >= TABLE_MAX_PAGES) {
        printf("Tried to flush page number out of bounds. %d > %d\n", page_num, TABLE_MAX_PAGES);
        exit(EXIT_FAILURE);
    }
    if (pager->pages[page_num] == NULL) {
        return;
    }

    if (lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET) == -1) {
        printf("Error seeking: %d\n", errno);
        exit(EXIT_FAILURE);
    }

    uint32_t bytes_written = write(pager->file_descriptor, pager->pages[page_num], PAGE_SIZE);
    if (bytes_written == -1) {
        printf("Error writing: %d\n", errno);
        exit(EXIT_FAILURE);
    }
}

void pager_flush_partial(Pager* pager, uint32_t page_num, uint32_t size) {
    if (page_num >= TABLE_MAX_PAGES) {
        printf("Tried to flush page number out of bounds. %d > %d\n", page_num, TABLE_MAX_PAGES);
        exit(EXIT_FAILURE);
    }
    if (pager->pages[page_num] == NULL) {
        return;
    }
    if (lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET) == -1) {
        printf("Error seeking: %d\n", errno);
        exit(EXIT_FAILURE);
    }
    uint32_t bytes_written = write(pager->file_descriptor, pager->pages[page_num], size);
    if (bytes_written == -1) {
        printf("Error writing: %d\n", errno);
        exit(EXIT_FAILURE);
    }
}

void pager_truncate(Pager* pager, uint32_t new_length) {
  if (new_length == pager->file_length) {
    return;
  }
#ifdef _WIN32
  int rc = _chsize(pager->file_descriptor, (long)new_length);
#else
  int rc = ftruncate(pager->file_descriptor, new_length);
#endif
  if (rc != 0) {
    printf("Error truncating file: %d\n", errno);
    exit(EXIT_FAILURE);
  }
  pager->file_length = new_length;
  pager->num_pages = new_length / PAGE_SIZE;
  if (new_length % PAGE_SIZE != 0) {
    pager->num_pages += 1;
  }

  for (uint32_t i = pager->num_pages; i < TABLE_MAX_PAGES; i++) {
    if (pager->pages[i] != NULL) {
      free(pager->pages[i]);
      pager->pages[i] = NULL;
    }
  }
}

Table* db_open(const char* filename) {
  Pager* pager = pager_open(filename);
  
  Table* table = malloc(sizeof(Table));
  table->pager = pager;
  if (pager->file_length == 0) {
    uint32_t num_rows = 0;
    if (lseek(pager->file_descriptor, 0, SEEK_SET) == -1) {
      printf("Error seeking: %d\n", errno);
      exit(EXIT_FAILURE);
    }
    int written = write(pager->file_descriptor, &num_rows, FILE_HEADER_SIZE);
    if (written == -1) {
      printf("Error writing: %d\n", errno);
      exit(EXIT_FAILURE);
    }
    pager->file_length = FILE_HEADER_SIZE;
    pager->num_pages = 1;
    table->num_rows = 0;
    return table;
  }

  if (pager->file_length < FILE_HEADER_SIZE) {
    printf("Db file too small. Corrupt file.\n");
    exit(EXIT_FAILURE);
  }

  if (lseek(pager->file_descriptor, 0, SEEK_SET) == -1) {
    printf("Error seeking: %d\n", errno);
    exit(EXIT_FAILURE);
  }
  uint32_t num_rows = 0;
  int bytes_read = read(pager->file_descriptor, &num_rows, FILE_HEADER_SIZE);
  if (bytes_read != (int)FILE_HEADER_SIZE) {
    printf("Error reading file header.\n");
    exit(EXIT_FAILURE);
  }
  uint32_t expected_length = FILE_HEADER_SIZE + num_rows * ROW_SIZE;
  if (pager->file_length != expected_length) {
    printf("Db file header/size mismatch. Corrupt file.\n");
    exit(EXIT_FAILURE);
  }
  table->num_rows = num_rows;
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
  uint32_t length = pager->file_length;
  uint32_t pages = pager->num_pages;
  for (uint32_t i = 0; i < pages; i++) {
    if (pager->pages[i] == NULL) {
      continue;
    }
    uint32_t bytes_to_write = PAGE_SIZE;
    uint32_t page_start = i * PAGE_SIZE;
    if (page_start + PAGE_SIZE > length) {
      bytes_to_write = length - page_start;
    }
    pager_flush_partial(pager, i, bytes_to_write);
    free(pager->pages[i]);
    pager->pages[i] = NULL;
  }

  int result = close(pager->file_descriptor);
  if (result == -1) {
      printf("Error closing db file.\n");
      exit(EXIT_FAILURE);
  }
  for (uint32_t i = 0; i < TABLE_MAX_PAGES; i++) {
      if (pager->pages[i]) {
          free(pager->pages[i]);
          pager->pages[i] = NULL;
      }
  }
  free(pager);
  free(table);
}

// ------------------------------------------------------------------------------------------------
// 6. SQL 编译器与虚拟机
// ------------------------------------------------------------------------------------------------

MetaCommandResult do_meta_command(InputBuffer* input_buffer, Table* table) {
  if (strcmp(input_buffer->buffer, ".exit") == 0) {
    db_close(table);
    exit(EXIT_SUCCESS);
  } else if (strcmp(input_buffer->buffer, ".help") == 0) {
    printf("Commands:\n");
    printf("  - insert <id> <username> <email>\n");
    printf("  - select\n");
    printf("  - select where id = <id>\n");
    printf("  - delete where id = <id>\n");
    printf("  - .exit\n");
    printf("  - .help\n");
    fflush(stdout);
    return META_COMMAND_SUCCESS;
  } else {
    return META_COMMAND_UNRECOGNIZED_COMMAND;
  }
}

PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement) {
    statement->type = STATEMENT_INSERT;
    statement->has_id_filter = false;

    char* keyword = strtok(input_buffer->buffer, " ");
    char* id_string = strtok(NULL, " ");
    char* username = strtok(NULL, " ");
    char* email = strtok(NULL, " ");

    if (id_string == NULL || username == NULL || email == NULL) {
        return PREPARE_SYNTAX_ERROR;
    }

    int id = atoi(id_string);
    if (id < 0) {
        return PREPARE_NEGATIVE_ID;
    }
    if (strlen(username) > COLUMN_USERNAME_SIZE) {
        return PREPARE_STRING_TOO_LONG;
    }
    if (strlen(email) > COLUMN_EMAIL_SIZE) {
        return PREPARE_STRING_TOO_LONG;
    }

    statement->row_to_insert.id = id;
    strcpy(statement->row_to_insert.username, username);
    strcpy(statement->row_to_insert.email, email);

    return PREPARE_SUCCESS;
}

PrepareResult prepare_select(InputBuffer* input_buffer, Statement* statement) {
  statement->type = STATEMENT_SELECT;
  statement->has_id_filter = false;

  char* keyword = strtok(input_buffer->buffer, " ");
  char* where_keyword = strtok(NULL, " ");
  if (where_keyword == NULL) {
    return PREPARE_SUCCESS;
  }
  if (strcmp(where_keyword, "where") != 0) {
    return PREPARE_UNRECOGNIZED_STATEMENT_FORMAT;
  }
  char* column = strtok(NULL, " ");
  char* equal_sign = strtok(NULL, " ");
  char* id_string = strtok(NULL, " ");
  if (column == NULL || equal_sign == NULL || id_string == NULL) {
    return PREPARE_SYNTAX_ERROR;
  }
  if (strcmp(column, "id") != 0 || strcmp(equal_sign, "=") != 0) {
    return PREPARE_UNRECOGNIZED_STATEMENT_FORMAT;
  }
  int id = atoi(id_string);
  if (id < 0) {
    return PREPARE_NEGATIVE_ID;
  }
  statement->has_id_filter = true;
  statement->id_filter = (uint32_t)id;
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

  if (where_keyword == NULL || column == NULL || equal_sign == NULL || id_string == NULL) {
    return PREPARE_SYNTAX_ERROR;
  }
  if (strcmp(where_keyword, "where") != 0 || strcmp(column, "id") != 0 || strcmp(equal_sign, "=") != 0) {
    return PREPARE_UNRECOGNIZED_STATEMENT_FORMAT;
  }
  int id = atoi(id_string);
  if (id < 0) {
    return PREPARE_NEGATIVE_ID;
  }
  statement->has_id_filter = true;
  statement->id_filter = (uint32_t)id;
  return PREPARE_SUCCESS;
}

PrepareResult prepare_statement(InputBuffer* input_buffer, Statement* statement) {
  if (strncmp(input_buffer->buffer, "insert", 6) == 0) {
    return prepare_insert(input_buffer, statement);
  }
  if (strncmp(input_buffer->buffer, "select", 6) == 0) {
    return prepare_select(input_buffer, statement);
  }
  if (strncmp(input_buffer->buffer, "delete", 6) == 0) {
    return prepare_delete(input_buffer, statement);
  }

  return PREPARE_UNRECOGNIZED_STATEMENT;
}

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
  if (table->num_rows >= TABLE_MAX_ROWS) {
     return EXECUTE_TABLE_FULL;
  }

  Row* row_to_insert = &(statement->row_to_insert);
  uint32_t existing_row_num = 0;
  if (table_find_by_id(table, row_to_insert->id, &existing_row_num)) {
    return EXECUTE_DUPLICATE_KEY;
  }
  
  void* page = row_slot(table, table->num_rows);
  serialize_row(row_to_insert, page);
  table->num_rows += 1;
  table->pager->file_length = FILE_HEADER_SIZE + table->num_rows * ROW_SIZE;
  if (table->pager->file_length % PAGE_SIZE == 0) {
    table->pager->num_pages = table->pager->file_length / PAGE_SIZE;
  } else {
    table->pager->num_pages = table->pager->file_length / PAGE_SIZE + 1;
  }
  table_write_header(table);
  uint32_t inserted_row_num = table->num_rows - 1;
  uint32_t inserted_byte_offset = FILE_HEADER_SIZE + inserted_row_num * ROW_SIZE;
  uint32_t inserted_page_num = inserted_byte_offset / PAGE_SIZE;
  pager_flush(table->pager, inserted_page_num);

  return EXECUTE_SUCCESS;
}

ExecuteResult execute_delete(Statement* statement, Table* table) {
  if (!statement->has_id_filter) {
    return EXECUTE_NOT_FOUND;
  }
  uint32_t row_num = 0;
  if (!table_find_by_id(table, statement->id_filter, &row_num)) {
    return EXECUTE_NOT_FOUND;
  }

  uint32_t last_row_num = table->num_rows - 1;
  if (row_num != last_row_num) {
    Row last_row;
    deserialize_row(row_slot(table, last_row_num), &last_row);
    serialize_row(&last_row, row_slot(table, row_num));
  }
  table->num_rows -= 1;
  table_write_header(table);
  uint32_t new_length = FILE_HEADER_SIZE + table->num_rows * ROW_SIZE;
  pager_truncate(table->pager, new_length);
  return EXECUTE_SUCCESS;
}

ExecuteResult execute_select(Statement* statement, Table* table) {
  Row row;
  if (statement->has_id_filter) {
    uint32_t row_num = 0;
    if (!table_find_by_id(table, statement->id_filter, &row_num)) {
      return EXECUTE_NOT_FOUND;
    }
    deserialize_row(row_slot(table, row_num), &row);
    printf("(%d, %s, %s)\n", row.id, row.username, row.email);
  } else {
    for (uint32_t i = 0; i < table->num_rows; i++) {
       deserialize_row(row_slot(table, i), &row);
       printf("(%d, %s, %s)\n", row.id, row.username, row.email);
    }
  }
  fflush(stdout);
  return EXECUTE_SUCCESS;
}

ExecuteResult execute_statement(Statement* statement, Table* table) {
  switch (statement->type) {
    case STATEMENT_INSERT:
      return execute_insert(statement, table);
    case STATEMENT_SELECT:
      return execute_select(statement, table);
    case STATEMENT_DELETE:
      return execute_delete(statement, table);
  }
  return EXECUTE_SUCCESS;
}

// ------------------------------------------------------------------------------------------------
// 7. 主循环 (REPL)
// ------------------------------------------------------------------------------------------------

int main(int argc, char* argv[]) {
  const char* filename = "mydb_v2.db";
  if (argc > 1) {
    filename = argv[1];
  }

  Table* table = db_open(filename);
  InputBuffer* input_buffer = new_input_buffer();

  printf("SimpleSQL Database v2.0\n");
  printf("Connected to database file: %s\n", filename);
  printf("Commands:\n");
  printf("  - insert <id> <username> <email>\n");
  printf("  - select\n");
  printf("  - select where id = <id>\n");
  printf("  - delete where id = <id>\n");
  printf("  - .exit\n");
  printf("  - .help\n\n");

  while (true) {
    print_prompt();
    read_input(input_buffer);

    if (input_buffer->input_length == 0) {
      continue;
    }

    if (input_buffer->buffer[0] == '.') {
      switch (do_meta_command(input_buffer, table)) {
        case META_COMMAND_SUCCESS:
          continue;
        case META_COMMAND_UNRECOGNIZED_COMMAND:
          printf("Unrecognized command '%s'\n", input_buffer->buffer);
          continue;
      }
    }

    Statement statement;
    switch (prepare_statement(input_buffer, &statement)) {
      case PREPARE_SUCCESS:
        break;
      case PREPARE_NEGATIVE_ID:
        printf("ID must be positive.\n");
        continue;
      case PREPARE_STRING_TOO_LONG:
        printf("String is too long.\n");
        continue;
      case PREPARE_SYNTAX_ERROR:
        printf("Syntax error. Could not parse statement.\n");
        continue;
      case PREPARE_UNRECOGNIZED_STATEMENT:
        printf("Unrecognized keyword at start of '%s'.\n", input_buffer->buffer);
        continue;
      case PREPARE_UNRECOGNIZED_STATEMENT_FORMAT:
        printf("Unrecognized statement format.\n");
        continue;
    }

    switch (execute_statement(&statement, table)) {
      case EXECUTE_SUCCESS:
        printf("Executed.\n");
        break;
      case EXECUTE_TABLE_FULL:
        printf("Error: Table full.\n");
        break;
      case EXECUTE_DUPLICATE_KEY:
        printf("Error: Duplicate key.\n");
        break;
      case EXECUTE_NOT_FOUND:
        printf("Not found.\n");
        break;
    }
    fflush(stdout);
  }
}
