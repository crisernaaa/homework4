#!/bin/bash

SERVER_PATH="../chat_server"

if [ ! -f "$SERVER_PATH" ]; then
echo "❌ ERROR: No se encuentra el servidor en $SERVER_PATH"
exit 1
fi

echo "🟢 Iniciando servidor..."
$SERVER_PATH &
SERVER_PID=$!

echo "Servidor PID = $SERVER_PID"
echo $SERVER_PID > server.pid

sleep 1
echo "Servidor corriendo."

