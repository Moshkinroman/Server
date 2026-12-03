#!/bin/bash

LOG="functional_test.log"
SERVER="./server/server"
CLIENT_FLOAT="./filer/client_float"
CONF=~/vcalc.conf
LOGFILE=~/vcalc.log

# Очистка
> $LOG
echo "==========================" >> $LOG
echo "Функциональное тестирование сервера (Вариант 35)" >> $LOG
echo "Дата: $(date)" >> $LOG
echo "==========================" >> $LOG

# Подготовка
echo "user:P@ssW0rd" > $CONF
> $LOGFILE

# ============================================
# Тест 1: Нормальное взаимодействие
# ============================================
echo "" >> $LOG
echo "Тест 1: Нормальное взаимодействие" >> $LOG
$SERVER -p 33333 -d $CONF -l $LOGFILE &
SERVER_PID=$!
sleep 1
$CLIENT_FLOAT -H SHA224 -S s >> $LOG 2>&1
sleep 1
kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

# ============================================
# Тест 2: Неверный логин
# ============================================
echo "" >> $LOG
echo "Тест 2: Неверный логин" >> $LOG
> $LOGFILE
echo "user:P@ssW0rd" > $CONF
$SERVER -p 33333 -d $CONF -l $LOGFILE &
SERVER_PID=$!
sleep 1
echo "wronguser" | nc -q 1 localhost 33333 >> $LOG 2>&1
sleep 1
kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

# ============================================
# Тест 3: Неверный пароль
# ============================================
echo "" >> $LOG
echo "Тест 3: Неверный пароль" >> $LOG
> $LOGFILE
echo "user:WrongPass123" > $CONF
$SERVER -p 33333 -d $CONF -l $LOGFILE &
SERVER_PID=$!
sleep 1
$CLIENT_FLOAT -H SHA224 -S s >> $LOG 2>&1
sleep 1
kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

# ============================================
# Тест 4: Устойчивость — нормальный клиент после ошибочного
# ============================================
echo "" >> $LOG
echo "Тест 4: Устойчивость (нормальный клиент после ошибочного)" >> $LOG
> $LOGFILE
echo "user:P@ssW0rd" > $CONF
$SERVER -p 33333 -d $CONF -l $LOGFILE &
SERVER_PID=$!
sleep 1

# Сначала клиент с неверным паролем
echo "user:WrongPass123" > $CONF
$CLIENT_FLOAT -H SHA224 -S s >> $LOG 2>&1
sleep 1

# Возвращаем правильный пароль и запускаем нормальный клиент
echo "user:P@ssW0rd" > $CONF
$CLIENT_FLOAT -H SHA224 -S s >> $LOG 2>&1
sleep 1

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

# ============================================
# Тест 5: Множественные подключения (10 клиентов)
# ============================================
echo "" >> $LOG
echo "Тест 5: 10 последовательных подключений" >> $LOG
> $LOGFILE
echo "user:P@ssW0rd" > $CONF
$SERVER -p 33333 -d $CONF -l $LOGFILE &
SERVER_PID=$!
sleep 1

for i in {1..10}; do
    echo "  Клиент $i..." >> $LOG
    $CLIENT_FLOAT -H SHA224 -S s >> $LOG 2>&1
    sleep 0.5
done

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

# ============================================
# Итог
# ============================================
echo "" >> $LOG
echo "==========================" >> $LOG
echo "Тестирование завершено" >> $LOG
echo "" >> $LOG
echo "Журнал сервера:" >> $LOG
cat $LOGFILE >> $LOG

echo "Результаты записаны в $LOG"
