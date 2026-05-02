# LocalMind.pro - QMake project file for Qt 5.12
# Build: qmake LocalMind.pro && mingw32-make

QT += core widgets sql network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

# C++ standard (MinGW 7.3 uses gnu++1y for C++14 by default)
# Note: MinGW 7.3.0 (GCC 7.3) has partial C++17 support
CONFIG += c++14 debug_and_release

# Target
TARGET = LocalMind
TEMPLATE = app

# Windows specific
win32 {
    DEFINES += _CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE

    # 强制使用 Qt 自带的 MinGW，避免 PATH 中其他 g++ 干扰
    QMAKE_CXX = D:/QT/Tools/mingw730_32/bin/g++.exe
    QMAKE_CC = D:/QT/Tools/mingw730_32/bin/gcc.exe
    QMAKE_LINK = D:/QT/Tools/mingw730_32/bin/g++.exe
    QMAKE_MAKE = D:/QT/Tools/mingw730_32/bin/mingw32-make.exe

    # zlib - 用于 DOCX raw Deflate 解压
    LIBS += -LD:/QT/Tools/mingw730_32/i686-w64-mingw32/lib -lz
}

# Compiler warnings (GCC/MinGW)
QMAKE_CXXFLAGS_WARN_ON += -Wall -Wextra

# Suppress MinGW warnings for unused parameters in Qt callbacks
QMAKE_CXXFLAGS += -Wno-unused-parameter

# Output directories
DESTDIR = $$PWD/bin
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR = $$PWD/build/moc
RCC_DIR = $$PWD/build/rcc
UI_DIR = $$PWD/build/ui

# Include paths
INCLUDEPATH += $$PWD/src

# ============================================================================
# Source files
# ============================================================================

# Model
SOURCES += \
    src/main.cpp \
    src/model/FileDocument.cpp \
    src/model/SearchResult.cpp \
    src/model/AIMessage.cpp \
    src/model/TaskInfo.cpp \
    src/model/KnowledgeDirectory.cpp \
    src/model/SearchHistory.cpp

HEADERS += \
    src/model/FileDocument.h \
    src/model/SearchResult.h \
    src/model/AIMessage.h \
    src/model/TaskInfo.h \
    src/model/KnowledgeDirectory.h \
    src/model/SearchHistory.h \
    src/model/Models.h

# Utils
SOURCES += \
    src/utils/Logger.cpp \
    src/utils/ConfigManager.cpp \
    src/utils/FileUtil.cpp \
    src/utils/HashUtil.cpp \
    src/utils/StringUtil.cpp \
    src/utils/JsonHelper.cpp

HEADERS += \
    src/utils/Logger.h \
    src/utils/ConfigManager.h \
    src/utils/FileUtil.h \
    src/utils/HashUtil.h \
    src/utils/StringUtil.h \
    src/utils/JsonHelper.h \
    src/utils/Utils.h

# Core
SOURCES += \
    src/core/MessageBus.cpp \
    src/core/ThreadPool.cpp \
    src/core/TaskScheduler.cpp \
    src/core/SearchManager.cpp \
    src/core/AppController.cpp

HEADERS += \
    src/core/MessageBus.h \
    src/core/ThreadPool.h \
    src/core/TaskScheduler.h \
    src/core/SearchManager.h \
    src/core/AppController.h \
    src/core/Core.h

# Storage
SOURCES += \
    src/storage/DBManager.cpp \
    src/storage/FileRepository.cpp \
    src/storage/IndexRepository.cpp \
    src/storage/HistoryRepository.cpp

HEADERS += \
    src/storage/DBManager.h \
    src/storage/FileRepository.h \
    src/storage/IndexRepository.h \
    src/storage/HistoryRepository.h \
    src/storage/Storage.h

# Parser
SOURCES += \
    src/parser/ParserFactory.cpp \
    src/parser/TxtParser.cpp \
    src/parser/MdParser.cpp \
    src/parser/PdfParser.cpp \
    src/parser/DocxParser.cpp \
    src/parser/CodeParser.cpp \
    src/parser/LogParser.cpp \
    src/parser/JsonParser.cpp \
    src/parser/SqlParser.cpp

HEADERS += \
    src/parser/IParser.h \
    src/parser/ParserFactory.h \
    src/parser/TxtParser.h \
    src/parser/MdParser.h \
    src/parser/PdfParser.h \
    src/parser/DocxParser.h \
    src/parser/CodeParser.h \
    src/parser/LogParser.h \
    src/parser/JsonParser.h \
    src/parser/SqlParser.h \
    src/parser/Parser.h

# Scanner
SOURCES += \
    src/scanner/FileMetaCollector.cpp \
    src/scanner/FileScanner.cpp \
    src/scanner/DirectoryWatcher.cpp

HEADERS += \
    src/scanner/FileMetaCollector.h \
    src/scanner/FileScanner.h \
    src/scanner/DirectoryWatcher.h \
    src/scanner/Scanner.h

# Index
SOURCES += \
    src/index/Tokenizer.cpp \
    src/index/InvertedIndex.cpp \
    src/index/BM25Ranker.cpp \
    src/index/SnippetGenerator.cpp \
    src/index/SearchEngine.cpp

HEADERS += \
    src/index/Tokenizer.h \
    src/index/InvertedIndex.h \
    src/index/BM25Ranker.h \
    src/index/SnippetGenerator.h \
    src/index/SearchEngine.h \
    src/index/Index.h

# AI
SOURCES += \
    src/ai/LLMClient.cpp \
    src/ai/PromptBuilder.cpp \
    src/ai/Retriever.cpp \
    src/ai/RAGPipeline.cpp

HEADERS += \
    src/ai/LLMClient.h \
    src/ai/PromptBuilder.h \
    src/ai/Retriever.h \
    src/ai/RAGPipeline.h \
    src/ai/AI.h

# UI
SOURCES += \
    src/ui/MainWindow.cpp \
    src/ui/SearchPanel.cpp \
    src/ui/FileTreePanel.cpp \
    src/ui/PreviewPanel.cpp \
    src/ui/AIChatPanel.cpp \
    src/ui/StatusBarPanel.cpp \
    src/ui/SettingsDialog.cpp

HEADERS += \
    src/ui/MainWindow.h \
    src/ui/SearchPanel.h \
    src/ui/FileTreePanel.h \
    src/ui/PreviewPanel.h \
    src/ui/AIChatPanel.h \
    src/ui/StatusBarPanel.h \
    src/ui/SettingsDialog.h \
    src/ui/UI.h

# ============================================================================
# Resources & Deployment
# ============================================================================

# Copy config and resources to build output
QMAKE_POST_LINK += $$quote(cmd /c xcopy /Y /I "$$PWD\\config" "$$DESTDIR\\config" >nul 2>&1 & xcopy /Y /I "$$PWD\\resources" "$$DESTDIR\\resources" >nul 2>&1 & if not exist "$$DESTDIR\\database" mkdir "$$DESTDIR\\database" & if not exist "$$DESTDIR\\logs" mkdir "$$DESTDIR\\logs")
