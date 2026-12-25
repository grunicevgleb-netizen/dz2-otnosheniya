# ДЗ 2 — бонусные задачи

Глеб, M3107. [Отчёт по трём задачам](bonusy.pdf).

- A. [Модель графа и результаты эксперимента](graph/README.md).
- B. [Замыкания отношений](bonus-b.md).
- C. [Число отношений с заданными свойствами](bonus-c.md).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Для воспроизведения эксперимента запустите собранный `graph` с аргументами `10000 50000 100`.
