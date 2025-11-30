#!/bin/bash

CLIENT_PATH="../chat_client"

if [ ! -f "$CLIENT_PATH" ]; then
echo "❌ ERROR: No se encuentra el cliente en $CLIENT_PATH"
exit 1
fi

echo "🔵 Iniciando 3 clientes..."

for i in 1 2 3; do
echo "Cliente $i conectándose..."
( echo "Hola desde cliente $i" | $CLIENT_PATH ) &
sleep 0.5
done

echo "Clientes conectados."

