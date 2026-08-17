#### USB_reader_ps3

Весь созданный код (пользовательский) содержится в папке User, все остальное это сгенерированный код CubeMx. Интеграция кода пользовательского осущесвлялась вызовами функций в коде сгененрированным CubeMx, старался это делать в местаx /**USER CODE BEGIN**/  /***USER CODE END***/ где это было возможно.

Есть git, там есть подробное описание что делалось

В проекте 5 потоков FreeRTOS пользовательских , 3 системных потока Ehternet  и 1 системный поток USB_Host,  все они живут пока включено устойство, работают в режиме вытеснения ,генерируются с помощью CubeMx

Пользовательские потоки:

  /* creation of defaultTask */

  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes); //поток по умолчанию создается CubeMX для инициализации USB и Ethernet

  /* creation of LedTask */

  LedTaskHandle = osThreadNew(LedTask_func, NULL, &LedTask_attributes); //поток обработки светодиодов

  /* creation of FatTask */

  FatTaskHandle = osThreadNew(FatTask_func, NULL, &FatTask_attributes); //поток обработки файловой системы

  /* creation of HttpTask */

  HttpTaskHandle = osThreadNew(HttpTask_func, NULL, &HttpTask_attributes);//поток создания Http сервера

  /* creation of TftpTask */

  TftpTaskHandle = osThreadNew(TftpTask_func, NULL, &TftpTask_attributes);//поток создания Tftp сервера

Системные потоки Ethernet:

"EthIf" - Интерфейсный поток Ethernet Обрабатывает передачу и прием Ethernet-кадров Связывает драйвер Ethernet HAL с LwIP

"EthLink" - Поток отслеживания состояния линии Мониторит состояние физического соединения (link status) Обрабатывает события подключения/отключения кабеля

"tcpip_thread" - Главный поток LwIP TCP/IP Создается автоматически LwIP при вызове tcpip_init() Обрабатывает все TCP/IP протоколы (IP, TCP, UDP, ICMP, IGMP) Наиболее важный системный поток LwIP

Системный поток USB:

`USBH_Process_OS -`  Управление состояниями USB-хоста, Обработка подключения/отключения устройств, Передача данных, Обслуживание классов устройств (HID, MSC, CDC и т.д.)
