# ThreadPool (C++17)

一个用于学习的线程池项目，支持固定线程数与 cached 模式扩容，并提供可返回结果的任务提交接口。

## 功能概览
- 固定模式 / cached 模式线程池
- 任务队列 + 条件变量同步
- Result/Any 结果返回（类 future 风格）

## 本地运行（Makefile）
```bash
make
make run
```

## Docker 环境
```bash
docker build -t threadpool-dev .
docker run --rm -it -v "$PWD:/workspace" threadpool-dev bash
```
容器内可直接 `make` / `make run`。

## 部署（生成 .so 并安装头文件）
```bash
g++ -std=c++17 -fPIC -shared threadpool.cpp -o libthreadpool.so -pthread
mkdir -p lib include
cp libthreadpool.so lib/
cp threadpool.h include/
```

## 学习要点
- 线程池设计与扩缩容策略
- 生产者/消费者模型
- 互斥锁、条件变量与同步
- 结果返回与类型擦除（Any）
- 资源回收与生命周期管理

## 分支演化
本项目通过 4 个分支展示完整演化过程（请确保都已推送到远程）：
- `threadpool/v1-void`：基础线程池（无返回值）
- `threadpool/v2-return`：支持返回值 Result/Any
- `threadpool/v3-cached`：cached 模式扩容
- `threadpool/v4-cleanup`：资源回收与析构
