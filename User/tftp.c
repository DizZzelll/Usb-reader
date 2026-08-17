
#include "lwip/apps/tftp_server.h"
#include "lwip/tcp.h"
#include <string.h>
#include "user.h"


#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "semphr.h"

extern osThreadId_t TftpTaskHandle;

void Notify_TftpTask(void){
    xTaskNotify(TftpTaskHandle, 1, eSetValueWithOverwrite);
}
//#define FILES_IN_RAM_MEMORY
#define FILES_IN_FAT

#ifdef FILES_IN_RAM_MEMORY
// Тестовые данные для эмуляции файлов
typedef struct {
    const char *name;
    const char *content;
    size_t size;
    size_t read_pos;  // Текущая позиция чтения
} test_file_t;

// Наши тестовые файлы
static test_file_t test_files[] = {
    {"test.txt", "Hello from STM32 TFTP server!\r\nLine 2\r\nLine 3", 45, 0},
    {"firmware.bin", "\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09", 10, 0},
    {"readme.txt", "TFTP Test Server v1.0\r\nAvailable files:\r\n- test.txt\r\n- firmware.bin", 58, 0},
    {NULL, NULL, 0, 0}  // Конец списка
};

// Поиск тестового файла по имени
static test_file_t* find_test_file(const char *fname) {
    for (int i = 0; test_files[i].name != NULL; i++) {
        if (strcmp(fname, test_files[i].name) == 0) {
            return &test_files[i];
        }
    }
    return NULL;
}

// ==========================================
// Открытие файла
// ==========================================
static void* my_tftp_open(const char *fname, const char *mode, u8_t write) {
    printf("TFTP open: file='%s', mode='%s', write=%d\n", fname, mode, write);
    
    // Проверяем режим (поддерживаем только 'octet' для бинарных файлов)
    if (strcmp(mode, "octet") != 0) {
        printf("Unsupported mode: %s (only octet supported)\n", mode);
        return NULL;
    }
    
    // Находим тестовый файл
    test_file_t *file = find_test_file(fname);
    
    if (write) {
        // ЗАПИСЬ файла (пока не реализуем)
        printf("Write request - not implemented yet\n");
        return NULL;
    } else {
        // ЧТЕНИЕ файла
        if (file) {
            // Сбрасываем позицию чтения
            file->read_pos = 0;
            printf("File found: %s, size=%d bytes\n", file->name, (int)file->size);
            return (void*)file;  // Возвращаем указатель на файл как handle
        } else {
            printf("File not found: %s\n", fname);
            return NULL;  // Файл не найден
        }
    }
}

// ==========================================
// Чтение из файла
// ==========================================
static int my_tftp_read(void *handle, void *buf, int bytes) {
    test_file_t *file = (test_file_t*)handle;
    
    printf("TFTP read: handle=%p, bytes=%d, pos=%d\n", 
           handle, bytes, (int)file->read_pos);
    
    // Проверяем, сколько осталось прочитать
    size_t remaining = file->size - file->read_pos;
    size_t to_read = (bytes < remaining) ? bytes : remaining;
    
    if (to_read > 0) {
        // Копируем данные из тестового файла
        memcpy(buf, file->content + file->read_pos, to_read);
        file->read_pos += to_read;
    }
    
    // Возвращаем количество прочитанных байт
    // (0 означает конец файла)
    return to_read;
}

// ==========================================
// Запись в файл (пока заглушка)
// ==========================================
static int my_tftp_write(void *handle, struct pbuf *p) {
    printf("TFTP write: received %d bytes of data\n", p->tot_len);
    
    // Для теста просто считаем, что запись успешна
    // В реальности нужно будет разобрать pbuf и записать данные
    
    return p->tot_len;  // Возвращаем количество записанных байт
}

// ==========================================
// Закрытие файла
// ==========================================
static void my_tftp_close(void *handle) {
    test_file_t *file = (test_file_t*)handle;
    printf("TFTP close: file='%s'\n", file->name);
    // Здесь можно освободить ресурсы если нужно
}
#endif

#ifdef FILES_IN_FAT
#include "ff.h"
// Глобальная файловая система (один экземпляр для всего приложения)
static FATFS g_fs;
static int g_fs_mounted = 0;  // Флаг, что диск уже смонтирован

// Структура для хранения информации о файле между вызовами
typedef struct {
    FIL fil;                    // FatFS файловый объект
    char fname[256];             // Имя файла (для отладки)
    uint32_t file_size;          // Размер файла (кэшируем при открытии)
    uint8_t is_open;             // Флаг открыт/закрыт
    uint8_t write_mode;          // Режим записи (для отладки)
} tftp_file_handle_t;

//------------------------------------------------------------------------------
// Вспомогательная функция для монтирования диска
static int ensure_disk_mounted(void)
{
    FRESULT res;
    
    // Если уже смонтировано, просто возвращаем успех
    if (g_fs_mounted) {
        return 1;
    }
    
    printf("Mounting USB disk...\n");
    
    // Монтируем диск
    res = f_mount(&g_fs, "0:", 1);  // 1 = mount immediately
    
    if (res == FR_OK) {
        g_fs_mounted = 1;
        printf("USB disk mounted successfully\n");
        
        // Показываем информацию о диске
        DWORD fre_clust, fre_sect, tot_sect;
        FATFS *fs;
        
        if (f_getfree("0:", &fre_clust, &fs) == FR_OK) {
            tot_sect = (fs->n_fatent - 2) * fs->csize;
            fre_sect = fre_clust * fs->csize;
            printf("  Total: %lu MB, Free: %lu MB\n",
                   tot_sect / 2048, fre_sect / 2048);
        }
        
        return 1;
    } else {
        printf("ERROR: Failed to mount USB disk: %d\n", res);
        return 0;
    }
}

//------------------------------------------------------------------------------
// Преобразование режима TFTP в режим FatFS
static BYTE tftp_mode_to_fatfs_mode(const char *mode, uint8_t write)
{
    if (write) {
        // Запись: создаем новый файл или перезаписываем
        return FA_WRITE | FA_CREATE_ALWAYS;
    } else {
        // Чтение: открываем существующий файл
        return FA_READ;
    }
}

//------------------------------------------------------------------------------
// Открытие файла
static void* my_tftp_open(const char *fname, const char *mode, uint8_t write)
{
    FRESULT res;
    tftp_file_handle_t *handle;
    
    printf("TFTP open: file='%s', mode='%s', write=%d\n", fname, mode, write);
    
    // Проверяем режим (поддерживаем только octet для бинарных файлов)
    if (strcmp(mode, "octet") != 0) {
        printf("Unsupported mode: %s (only octet supported)\n", mode);
        return NULL;
    }
    
    // █████████████████████████████████████████████████████████████████
    // █  ВАЖНО: МОНТИРУЕМ ДИСК ПЕРЕД КАЖДЫМ ОТКРЫТИЕМ               █
    // █  (если еще не смонтирован)                                   █
    // █████████████████████████████████████████████████████████████████
    if (!ensure_disk_mounted()) {
        printf("ERROR: USB disk not available\n");
        return NULL;
    }
    
    // Выделяем память под handle
    handle = (tftp_file_handle_t*)malloc(sizeof(tftp_file_handle_t));//pvPortMalloc(sizeof(tftp_file_handle_t));
    if (handle == NULL) {
        printf("ERROR: Out of memory for file handle\n");
        return NULL;
    }
    
    memset(handle, 0, sizeof(tftp_file_handle_t));
    strncpy(handle->fname, fname, sizeof(handle->fname) - 1);
    handle->write_mode = write;
    
    // Открываем файл (диск уже смонтирован)
    res = f_open(&handle->fil, fname, tftp_mode_to_fatfs_mode(mode, write));
    
    if (res != FR_OK) {
        printf("ERROR: f_open failed with error: %d\n", res);
        
        // Расшифровка ошибки для отладки
        switch(res) {
            case FR_NO_FILE:
                printf("  Reason: File not found\n");
                break;
            case FR_NO_PATH:
                printf("  Reason: Path not found\n");
                break;
            case FR_DENIED:
                printf("  Reason: Access denied\n");
                break;
            case FR_NOT_READY:
                printf("  Reason: Disk not ready\n");
                break;
            default:
                printf("  Reason: Error code %d\n", res);
                break;
        }
        
        free(handle);//vPortFree(handle);
        return NULL;
    }
    
    handle->is_open = 1;
    handle->file_size = f_size(&handle->fil);
    
    // Для отладки
    if (!write) {
        printf("  File opened for READ, size: %lu bytes\n", handle->file_size);
    } else {
        printf("  File opened for WRITE\n");
    }
    
    return (void*)handle;
}

//------------------------------------------------------------------------------
// Чтение из файла
static int my_tftp_read(void *handle, void *buf, int bytes)
{
    tftp_file_handle_t *fh = (tftp_file_handle_t*)handle;
    UINT br;
    FRESULT res;
    
    // Проверка валидности handle
    if (fh == NULL || !fh->is_open) {
        printf("ERROR: TFTP read with invalid handle\n");
        return -1;
    }
    
    // Проверка режима (не должно быть записи)
    if (fh->write_mode) {
        printf("ERROR: TFTP read called on file opened for writing\n");
        return -1;
    }
    
    // Читаем данные
    res = f_read(&fh->fil, buf, bytes, &br);
    
    if (res == FR_OK) {
        // Для отладки показываем прогресс
        if (br > 0) {
            printf("TFTP read: %d bytes from '%s' [%lu/%lu]\n", 
                   br, fh->fname, f_tell(&fh->fil), fh->file_size);
        } else {
            printf("TFTP read: END OF FILE '%s'\n", fh->fname);
        }
        return br;
    } else {
        printf("ERROR: TFTP read error %d from '%s'\n", res, fh->fname);
        return -1;
    }
}

//------------------------------------------------------------------------------
// Запись в файл (для PUT запросов)
static int my_tftp_write(void *handle, struct pbuf *p)
{
    tftp_file_handle_t *fh = (tftp_file_handle_t*)handle;
    UINT bw;
    FRESULT res;
    int total_written = 0;
    struct pbuf *q;
    
    if (fh == NULL || !fh->is_open) {
        printf("ERROR: TFTP write with invalid handle\n");
        return -1;
    }
    
    // Проверка режима
    if (!fh->write_mode) {
        printf("ERROR: TFTP write called on file opened for reading\n");
        return -1;
    }
    
    // pbuf может быть цепочечным, записываем все части
    for (q = p; q != NULL; q = q->next) {
        res = f_write(&fh->fil, q->payload, q->len, &bw);
        
        if (res != FR_OK) {
            printf("ERROR: f_write error %d at offset %lu\n", 
                   res, f_tell(&fh->fil));
            return -1;
        }
        
        if (bw != q->len) {
            printf("ERROR: Short write: %d of %d bytes\n", bw, q->len);
            return -1;
        }
        
        total_written += bw;
    }
    
    printf("TFTP write: %d bytes to '%s', pos=%lu\n", 
           total_written, fh->fname, f_tell(&fh->fil));
    
    return total_written;
}

//------------------------------------------------------------------------------
// Закрытие файла
static void my_tftp_close(void *handle)
{
    tftp_file_handle_t *fh = (tftp_file_handle_t*)handle;
    
    if (fh == NULL) {
        return;
    }
    
    printf("TFTP close: '%s' (%s)", 
           fh->fname, fh->write_mode ? "WRITE" : "READ");
    
    if (fh->write_mode) {
        printf(", total written: %lu bytes", f_tell(&fh->fil));
    } else {
        printf(", size: %lu bytes", fh->file_size);
    }
    printf("\n");
    
    if (fh->is_open) {
        // Для записи делаем sync перед закрытием
        if (fh->write_mode) {
            f_sync(&fh->fil);
        }
        
        // Закрываем файл
        f_close(&fh->fil);
        fh->is_open = 0;
    }
    
    // Освобождаем память
    //vPortFree(fh);
    free(fh);
}

//------------------------------------------------------------------------------
// Принудительное перемонтирование диска (если нужно)
void tftp_remount_disk(void)
{
    FRESULT res;
    
    printf("Remounting USB disk...\n");
    
    // Сначала размонтируем
    if (g_fs_mounted) {
        f_mount(NULL, "0:", 0);  // NULL = демонтировать
        g_fs_mounted = 0;
    }
    
    // Затем монтируем заново
    res = f_mount(&g_fs, "0:", 1);
    
    if (res == FR_OK) {
        g_fs_mounted = 1;
        printf("USB disk remounted successfully\n");
    } else {
        printf("ERROR: Failed to remount USB disk: %d\n", res);
    }
}

//------------------------------------------------------------------------------
// Проверка доступности диска
int tftp_check_disk_ready(void)
{
    if (!g_fs_mounted) {
        if (!ensure_disk_mounted()) {
            return 0;
        }
    }
    
    FATFS *fs;
    DWORD fre_clust, fre_sect, tot_sect;
    
    if (f_getfree("0:", &fre_clust, &fs) == FR_OK) {
        tot_sect = (fs->n_fatent - 2) * fs->csize;
        fre_sect = fre_clust * fs->csize;
        
        printf("USB Disk: %lu MB total, %lu MB free\n",
               tot_sect / 2048, fre_sect / 2048);
        return 1;
    }
    
    return 0;
}

//------------------------------------------------------------------------------
// Показать файлы в корне
void tftp_list_root_files(void)
{
    if (!g_fs_mounted) {
        if (!ensure_disk_mounted()) {
            printf("Cannot list files: USB disk not mounted\n");
            return;
        }
    }
    
    DIR dir;
    FILINFO fno;
    FRESULT res;
    
    res = f_opendir(&dir, "0:");
    if (res != FR_OK) {
        printf("Failed to open root directory: %d\n", res);
        return;
    }
    
    printf("\nFiles in root directory:\n");
    printf("------------------------\n");
    
    for (;;) {
        res = f_readdir(&dir, &fno);
        if (res != FR_OK || fno.fname[0] == 0) {
            break;
        }
        
        if (fno.fattrib & AM_DIR) {
            printf("  [DIR]  %s\n", fno.fname);
        } else {
            printf("  [FILE] %-20s %10lu bytes\n", 
                   fno.fname, fno.fsize);
        }
    }
    
    f_closedir(&dir);
    printf("------------------------\n\n");
}
#endif

void TftpTask_func(void *argument){
    
    uint32_t notification;
    xTaskNotifyWait(0, 0, &notification, portMAX_DELAY);
        // Структура с нашими callback-функциями
    static const struct tftp_context ctx = {
        .open  = my_tftp_open,
        .close = my_tftp_close,
        .read  = my_tftp_read,
        .write = my_tftp_write
    };
    
    // Инициализируем TFTP сервер
    err_t err = tftp_init(&ctx);
    
    if (err == ERR_OK) {
        printf("TFTP server initialized successfully on port 69\n");
#ifdef FILES_IN_RAM_MEMORY
        printf("Available test files:\n");
        for (int i = 0; test_files[i].name != NULL; i++) {
            printf("  - %s (%d bytes)\n", 
                   test_files[i].name, (int)test_files[i].size);
        }
#endif
    } else {
        printf("TFTP server initialization failed: %d\n", err);
    }
    
    while(1){
        osDelay(100);
    }
}