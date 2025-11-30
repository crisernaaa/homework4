#!/bin/bash

CLIENT_PATH="../chat_client"

if [ ! -f "$CLIENT_PATH" ]; then
echo "❌ ERROR: No se encuentra el cliente."
exit 1
fi

echo "⚠️ Probando desconexiones abruptas"

for i in 1 2 3; do
echo "Cliente $i conectándose..."
$CLIENT_PATH &
PID=$!
echo "Matando cliente $i (PID $PID)..."
sleep 1
kill -9 $PID
done

echo "Prueba de desconexiones completa."

