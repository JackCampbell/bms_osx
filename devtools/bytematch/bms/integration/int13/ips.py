#!/usr/bin/env python3
"""Print the faulting thread of a macOS .ips crash report with file:line from atos.

usage: ips.py <report.ips> [max frames]"""
import json
import subprocess
import sys


def main():
    text = open(sys.argv[1]).read()
    body = json.loads(text.split('\n', 1)[1])
    limit = int(sys.argv[2]) if len(sys.argv) > 2 else 30
    images = body['usedImages']
    exception = body.get('exception', {})
    print(body.get('procName'), exception.get('type'), exception.get('signal'), exception.get('subtype', ''))
    if body.get('asi'):
        print('asi:', body['asi'])
    thread = body['threads'][body.get('faultingThread', 0)]
    print('thread', body.get('faultingThread'), thread.get('name', ''), thread.get('queue', ''))
    for number, frame in enumerate(thread['frames'][:limit]):
        image = images[frame['imageIndex']]
        path, name = image.get('path', ''), image.get('name', '?')
        where = frame.get('symbol', '?') + ' + %s' % frame.get('symbolLocation', '')
        if '/blackmesa-work/' in path:
            address = image['base'] + frame['imageOffset']
            if number:
                address -= 4
            result = subprocess.run(['atos', '-o', path, '-l', hex(image['base']), hex(address)],
                                    capture_output=True, text=True).stdout.strip()
            where = result or where
        print('%2d %-24s %s' % (number, name, where[:230]))


if __name__ == '__main__':
    main()
