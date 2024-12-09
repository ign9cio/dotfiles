#!/usr/bin/env python3
import subprocess


def escape_html(text):
    return (text.replace('&', '&amp;')
                .replace('<', '&lt;')
                .replace('>', '&gt;')
                .replace('"', '&quot;')
                .replace("'", '&#39;'))

def get_player_metadata(player, metadata_field):
    try:
        result = subprocess.run(
            ['playerctl', 'metadata', '--player', player, '--format', metadata_field],
            capture_output=True, text=True, check=True
        )
        return result.stdout.strip()
    except subprocess.CalledProcessError:
        return ''

def get_status(player):
    try:
        result = subprocess.run(
            ['playerctl', '--player', player, 'status'],
            capture_output=True, text=True, check=True
        )
        return result.stdout.strip()
    except subprocess.CalledProcessError:
        return ''


def main():
    player = 'spotify_player'

    status = get_status(player)

    title = get_player_metadata(player, '{{xesam:title}}')
    artist = get_player_metadata(player, '{{xesam:artist}}')
    album = get_player_metadata(player, '{{xesam:album}}')

    title = escape_html(title)
    artist = escape_html(artist)
    album = escape_html(album)

    tooltip = f"󰎇  {title}\\n󰠃  {artist}"
    if album:
        tooltip += f'\\n󰀥  {album}'

    if status == "Playing" and title:
        icon = ""
        print(f'{{"text": "{icon}   {title} | {artist}", "tooltip": "{tooltip}"}}')
    elif status == "Paused":
        icon = ""
        print(f'{{"text": "{icon} {title} | {artist}", "tooltip": "{tooltip}"}}')

if __name__ == "__main__":
    main()
