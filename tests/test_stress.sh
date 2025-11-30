#!/bin/bash

CLIENT_PATH="../chat_client"

if [ ! -f "$CLIENT_PATH" ]; then
echo "❌ ERROR: No se encuentra el cliente en $CLIENT_PATH"
exit 1
fi

echo "🔥 Iniciando stress test: 100 mensajes rápidos"

for i in {1..100}; do
( echo "msg $i" | $CLIENT_PATH ) &
done

echo "Enviados 100 mensajes."
sleep 2

