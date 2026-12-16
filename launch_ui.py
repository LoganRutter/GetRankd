# Local bridge between the browser, replay importer, and C++ program.
import base64
import json
import subprocess
import tempfile
import webbrowser
import os
from pathlib import Path
from http.server import BaseHTTPRequestHandler, HTTPServer

ROOT = Path(__file__).resolve().parent
ENGINE = ROOT / ('GetRankd.exe' if os.name == 'nt' else 'GetRankd')


def analyze(path):
    result = subprocess.run([str(ENGINE), str(path), '--json'], capture_output=True, timeout=30)
    if result.returncode:
        raise ValueError(result.stdout.decode('utf-8', errors='replace').strip() or 'C++ analysis failed.')
    return json.loads(result.stdout.decode('utf-8'))


class Handler(BaseHTTPRequestHandler):
    def reply(self, data, status=200, kind='application/json'):
        if kind == 'application/json':
            data = json.dumps(data).encode()
        self.send_response(status)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        try:
            if self.path == '/':
                self.reply((ROOT / 'dashboard.html').read_bytes(), kind='text/html; charset=utf-8')
            elif self.path == '/sample':
                self.reply({'data': analyze(ROOT / 'sample_stats.csv'), 'label': 'Sample series (fictional)', 'warning': ''})
            else:
                self.reply({'error': 'Not found'}, 404)
        except Exception as e:
            self.reply({'error': str(e)}, 400)

    def do_POST(self):
        try:
            if self.path != '/import':
                return self.reply({'error': 'Not found'}, 404)
            size = int(self.headers.get('Content-Length', 0))
            if not 0 < size <= 100 * 1024 * 1024:
                raise ValueError('Upload must be smaller than 100 MB.')
            files = json.loads(self.rfile.read(size))
            if not isinstance(files, list) or not 1 <= len(files) <= 30:
                raise ValueError('Choose 1 to 30 files.')
            with tempfile.TemporaryDirectory() as folder:
                paths = []
                for i, item in enumerate(files):
                    suffix = Path(item['name']).suffix.lower()
                    if suffix not in ('.csv', '.replay', '.json'):
                        raise ValueError('Choose replay, JSON or CSV files.')
                    path = Path(folder) / (str(i+1) + suffix)
                    path.write_bytes(base64.b64decode(item['data'], validate=True))
                    paths.append(path)
                warning = ''
                if any(p.suffix == '.csv' for p in paths):
                    if len(paths) != 1:
                        raise ValueError('Choose a single CSV or a group of replay files.')
                    csv_path = paths[0]
                else:
                    import sys
                    result = subprocess.run([sys.executable, str(ROOT / 'import_replays.py'), *map(str, paths)], cwd=folder, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=120)
                    if result.returncode:
                        raise ValueError(result.stderr.strip() or 'Replay conversion failed.')
                    warning = '\n'.join(line for line in result.stdout.splitlines() if line.startswith('Warning'))
                    csv_path = Path(folder) / 'replay_stats.csv'
                self.reply({'data': analyze(csv_path), 'label': ', '.join(item['name'] for item in files), 'warning': warning})
        except Exception as e:
            self.reply({'error': str(e)}, 400)


if __name__ == '__main__':
    if not ENGINE.exists():
        raise SystemExit('Compile the updated GetRankd.cpp first.')
    server = HTTPServer(('127.0.0.1', 0), Handler)
    url = f'http://127.0.0.1:{server.server_port}'
    print('GetRankd is running at', url, '\nPress Ctrl+C to stop.', flush=True)
    webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.server_close()
