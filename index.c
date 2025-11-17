#include <stdio.h>
#include <stdlib.h> // Để dùng qsort
#include <string.h>
#include <ctype.h>  // Để dùng isalpha, tolower, isupper

// --- Các hằng số định nghĩa ---
#define MAX_WORD_LEN 100         // Độ dài tối đa của một từ
#define MAX_STOP_WORDS 100       // Số lượng từ dừng tối đa
#define MAX_INDEX_WORDS 10000    // Số lượng từ duy nhất tối đa trong bảng chỉ mục
#define MAX_LINE_LIST_LEN 8192   // Độ dài tối đa cho chuỗi lưu chỉ số dòng

// --- Tên tệp đầu vào ---
// const char* INPUT_FILE = "vanban.txt"; // Tệp văn bản cần lập chỉ mục
const char* INPUT_FILE = "vanban.txt"; // Bạn có thể đổi sang tệp này để thử
const char* STOPW_FILE = "stopw.txt"; // Tệp chứa các từ dừng

// --- Cấu trúc dữ liệu ---

/**
 * @brief Cấu trúc lưu một mục từ trong bảng chỉ mục.
 *
 */
typedef struct {
    char word[MAX_WORD_LEN];          // Từ (đã chuyển về chữ thường)
    int count;                        // Số lần xuất hiện
    char lineNumbers[MAX_LINE_LIST_LEN]; // Chuỗi lưu các chỉ số dòng
    int lastLine;                     // Dùng để tránh lặp lại chỉ số dòng
} IndexEntry;

// --- Biến toàn cục ---
IndexEntry indexTable[MAX_INDEX_WORDS]; // Mảng lưu bảng chỉ mục
int indexWordCount = 0;                 // Số lượng từ duy nhất hiện tại

char stopWords[MAX_STOP_WORDS][MAX_WORD_LEN]; // Mảng lưu các từ dừng
int stopWordCount = 0;                  // Số lượng từ dừng hiện tại

// --- Khai báo hàm ---
void loadStopWords(const char* filename);
int isStopWord(const char* word);
void processTextFile(const char* filename);
void processWord(char* word, int lineNumber, int isProperNounCandidate, int isAfterSentenceEnd);
void addWordToIndex(char* word, int lineNumber);
int compareEntries(const void* a, const void* b);
void sortIndex();
void printIndex();

// --- Hàm Main ---
int main() {
    // Nạp danh sách từ dừng từ tệp "stopw.txt"
    loadStopWords(STOPW_FILE);

    // Xử lý tệp văn bản chính "vanban.txt"
    processTextFile(INPUT_FILE);

    // Sắp xếp bảng chỉ mục theo thứ tự từ điển
    sortIndex();

    // In kết quả ra màn hình
    printf("--- KET QUA BANG CHI MUC CHO TEP: %s ---\n", INPUT_FILE);
    printIndex();
    printf("---------------------------------------------\n");

    return 0;
}

/**
 * @brief Đọc tệp từ dừng (stopw.txt) và lưu vào mảng stopWords.
 *
 */
void loadStopWords(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("Loi: Khong mo duoc tep stopw.txt");
        return;
    }

    // Đọc từng từ (mỗi từ một dòng) cho đến khi hết tệp
    while (stopWordCount < MAX_STOP_WORDS && 
           fscanf(file, "%s", stopWords[stopWordCount]) == 1) {
        stopWordCount++;
    }

    fclose(file);
}

/**
 * @brief Kiểm tra xem một từ có nằm trong danh sách từ dừng hay không.
 *
 */
int isStopWord(const char* word) {
    for (int i = 0; i < stopWordCount; i++) {
        if (strcmp(word, stopWords[i]) == 0) {
            return 1; // Là từ dừng
        }
    }
    return 0; // Không phải từ dừng
}

/**
 * @brief Đọc và xử lý tệp văn bản chính. (Đã sửa lỗi logic danh từ riêng)
 *
 */
void processTextFile(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("Loi: Khong mo duoc tep vanban.txt");
        return;
    }

    char currentWord[MAX_WORD_LEN];
    int wordIndex = 0;
    int c;
    int lineNumber = 1;

    // Trạng thái để kiểm tra danh từ riêng
    int isAfterSentenceEnd = 1; // Giả định đầu tệp là đầu câu
    int isProperNounCandidate = 0;

    // Đọc từng ký tự cho đến hết tệp
    while ((c = fgetc(file)) != EOF) {
        // Nếu là chữ cái (a-z, A-Z)
        if (isalpha(c)) {
            if (wordIndex < MAX_WORD_LEN - 1) {
                // Kiểm tra ký tự đầu tiên của từ
                if (wordIndex == 0) {
                    if (isupper(c)) {
                        isProperNounCandidate = 1; 
                    } else {
                        // FIX: Phải reset nếu chữ cái đầu là chữ thường
                        isProperNounCandidate = 0;
                    }
                }
                // Chuyển về chữ thường và thêm vào từ
                currentWord[wordIndex++] = tolower(c);
            }
        } 
        // Nếu là ký tự kết thúc từ (không phải chữ cái)
        else {
            // Nếu có từ đang xử lý dở
            if (wordIndex > 0) {
                currentWord[wordIndex] = '\0'; // Kết thúc chuỗi
                
                // Gửi từ đi để xử lý (sử dụng trạng thái isAfterSentenceEnd CŨ)
                processWord(currentWord, lineNumber, isProperNounCandidate, isAfterSentenceEnd);
                
                // Reset lại từ hiện tại
                wordIndex = 0;
                // Không reset isProperNounCandidate ở đây, 
                // nó sẽ được đặt ở ký tự đầu tiên của từ tiếp theo.
            }

            // Cập nhật trạng thái MỚI cho việc xét danh từ riêng
            if (c == '.' || c == '?' || c == '!') {
                isAfterSentenceEnd = 1; 
            } else if (c == '\n') {
                lineNumber++;
                isAfterSentenceEnd = 1; // Đầu dòng cũng coi như đầu câu
            } else {
                // FIX: Bất kỳ ký tự nào khác (kể cả dấu cách, dấu phẩy)
                // đều có nghĩa là từ tiếp theo KHÔNG nằm ở đầu câu.
                isAfterSentenceEnd = 0;
            }
        }
    }

    // Xử lý từ cuối cùng nếu tệp không kết thúc bằng ký tự xuống dòng
    if (wordIndex > 0) {
        currentWord[wordIndex] = '\0';
        processWord(currentWord, lineNumber, isProperNounCandidate, isAfterSentenceEnd);
    }

    fclose(file); 
}

/**
 * @brief Xử lý một từ sau khi đã trích xuất. (Đã sửa lỗi U.S.)
 * Quyết định xem có nên bỏ qua (từ dừng, danh từ riêng) hay thêm vào chỉ mục.
 *
 */
void processWord(char* word, int lineNumber, int isProperNounCandidate, int isAfterSentenceEnd) {
    
    // * SỬA LỖI MỚI: Bỏ qua các từ chỉ có 1 ký tự *
    // Điều này giải quyết vấn đề "U.S." bị tách thành "u" và "s".
    if (strlen(word) <= 1) {
        return; 
    }

    // 1. Kiểm tra điều kiện danh từ riêng
    // "là những từ có chữ cái đầu là chữ hoa nhưng không đứng sau dấu chấm câu"
    if (isProperNounCandidate && !isAfterSentenceEnd) {
        return; // Bỏ qua, đây là danh từ riêng
    }

    // 2. Kiểm tra từ dừng (stop word)
    if (isStopWord(word)) {
        return; // Bỏ qua, đây là từ dừng
    }

    // 3. Nếu từ hợp lệ, thêm vào bảng chỉ mục
    addWordToIndex(word, lineNumber);
}

/**
 * @brief Thêm một từ hợp lệ vào bảng chỉ mục (hoặc cập nhật nếu đã tồn tại).
 *
 */
void addWordToIndex(char* word, int lineNumber) {
    int foundIndex = -1;

    // Tìm kiếm xem từ đã có trong bảng chỉ mục chưa
    for (int i = 0; i < indexWordCount; i++) {
        if (strcmp(indexTable[i].word, word) == 0) {
            foundIndex = i;
            break;
        }
    }

    // Nếu từ đã tồn tại
    if (foundIndex != -1) {
        indexTable[foundIndex].count++; // Tăng số lần xuất hiện
        
        // Chỉ thêm chỉ số dòng nếu nó khác với lần cuối cùng
        if (indexTable[foundIndex].lastLine != lineNumber) {
            // Thêm chỉ số dòng mới vào chuỗi
            // (Đảm bảo đủ bộ đệm)
            char lineStr[20];
            sprintf(lineStr, ",%d", lineNumber);
            
            if (strlen(indexTable[foundIndex].lineNumbers) + strlen(lineStr) < MAX_LINE_LIST_LEN) {
                strcat(indexTable[foundIndex].lineNumbers, lineStr); 
            }
            indexTable[foundIndex].lastLine = lineNumber;
        }
    } 
    // Nếu từ chưa có và bảng chỉ mục còn chỗ
    else if (indexWordCount < MAX_INDEX_WORDS) {
        strcpy(indexTable[indexWordCount].word, word);
        indexTable[indexWordCount].count = 1;
        indexTable[indexWordCount].lastLine = lineNumber;
        
        // Khởi tạo chuỗi chỉ số dòng
        sprintf(indexTable[indexWordCount].lineNumbers, "%d", lineNumber);
        
        indexWordCount++; // Tăng số lượng từ duy nhất
    }
}

/**
 * @brief Hàm so sánh cho qsort, dùng để sắp xếp theo thứ tự từ điển.
 *
 */
int compareEntries(const void* a, const void* b) {
    IndexEntry* entryA = (IndexEntry*)a;
    IndexEntry* entryB = (IndexEntry*)b;
    return strcmp(entryA->word, entryB->word);
}

/**
 * @brief Sắp xếp bảng chỉ mục indexTable.
 */
void sortIndex() {
    qsort(indexTable, indexWordCount, sizeof(IndexEntry), compareEntries);
}

/**
 * @brief In bảng chỉ mục đã sắp xếp ra màn hình.
 *
 */
void printIndex() {
    for (int i = 0; i < indexWordCount; i++) {
        // Định dạng: <từ> <số lần>,<danh sách dòng>
        // Ví dụ: ant 2,4,6
        printf("%s %d,%s\n", 
               indexTable[i].word, 
               indexTable[i].count, 
               indexTable[i].lineNumbers);
    }
}