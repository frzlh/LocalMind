# LocalMind

AI增强本地知识库与全文检索桌面平台

## 技术栈

- C++17 / Qt 6 / SQLite / CMake

## 构建

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=<Qt6安装路径>
cmake --build . --config Release
```

## 功能

- 多目录知识库扫描与管理
- 10种文件格式解析 (txt/md/pdf/docx/cpp/h/hpp/json/log/sql)
- 本地SQLite全文检索 + BM25排序
- 关键词高亮与文档预览
- AI增强RAG问答（支持OpenAI兼容API）
- 实时文件系统监听与增量更新
