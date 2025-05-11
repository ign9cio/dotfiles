#!/bin/bash

if pidof spotify > /dev/null; then
    song_info=$(playerctl metadata --player spotify --format '  {{title}} | {{artist}}')
    echo "$song_info"
else
    echo ""
fi

