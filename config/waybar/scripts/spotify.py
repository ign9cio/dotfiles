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


def truncate_title(title, max_length=30):
    if len(title) > max_length:
        return title[:max_length] + "..."
    return title


def main():
    player = 'spotify'

    status = get_player_metadata(player, '{{lc(status)}}')

    title = get_player_metadata(player, '{{xesam:title}}')
    artist = get_player_metadata(player, '{{xesam:artist}}')
    album = get_player_metadata(player, '{{xesam:album}}')

    title = truncate_title(escape_html(title))
    artist = escape_html(artist)
    album = escape_html(album)

    tooltip = f'󰎇 {title}\\n󰠃 {artist}'
    if album:
        tooltip += f'\\n󰀥 {album}'

    if status == 'paused':
        icon = ""
    else:
        icon = ""
    if not title:
        tooltip = "loading..."

    print(f'{{"text": "{icon} {title}", "tooltip": "{tooltip}"}}')

if __name__ == '__main__':
    main()
