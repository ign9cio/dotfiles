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


def main():
    player = 'firefox'

    status = get_player_metadata(player, '{{lc(status)}}')
    url = get_player_metadata(player, '{{xesam:url}}')

    if 'music.youtube.com' in url:
        title = get_player_metadata(player, '{{xesam:title}}')
        artist = get_player_metadata(player, '{{xesam:artist}}')
        album = get_player_metadata(player, '{{xesam:album}}')

        title = escape_html(title)
        artist = escape_html(artist)
        album = escape_html(album)

        tooltip = f'󰎇 {title}\\n󰠃  {artist}'
        if album:
            tooltip += f'\\n󰀥 {album}'

        if status == 'playing':
            icon = ""
            print(f'{{"text": "{icon}   {title} | {artist}", "tooltip": "{tooltip}"}}')
        elif status == 'paused':
            icon = ""
            print(f'{{"text": "{icon}   {title} | {artist}", "tooltip": "{tooltip}"}}')

if __name__ == '__main__':
    main()
