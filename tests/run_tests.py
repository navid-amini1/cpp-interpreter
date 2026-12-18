from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def run_case(source, stdin):
    def execute(path):
        return subprocess.run([str(executable), str(path)], input=stdin,
                              capture_output=True, timeout=20)

    # Only the temporary copy lacks a physical newline.
    if source.name in {'syntax-final-line-without-newline.txt',
                       'syntax-indent-no-final-newline.txt', 'missing-loop-newline.txt'}:
        with TemporaryDirectory() as directory:
            malformed = Path(directory) / source.name
            malformed.write_bytes(source.read_bytes().removesuffix(b'\n'))
            return execute(malformed)
    return execute(source)


root = Path(__file__).resolve().parent.parent
executable = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / 'interpreter.x'
count = 0
failures = 0
for folder in ('valid', 'invalid', 'phase4', 'phase5'):
    for source in sorted((root / 'tests' / folder).glob('*.txt')):
        count += 1
        data = source.with_suffix('.in')
        expected = source.with_suffix('.out')
        diagnostic = source.with_suffix('.err')
        invalid = folder == 'invalid' or source.name.startswith(('runtime-', 'syntax-'))
        try:
            result = run_case(source, data.read_bytes() if data.exists() else b'')
            output = result.stdout.decode()
            error = result.stderr.decode()
            passed = result.returncode == (1 if invalid else 0)
            passed = passed and (bool(error) if invalid else not error)
            if expected.exists():
                passed = passed and output == expected.read_bytes().decode()
            if diagnostic.exists():
                passed = passed and diagnostic.read_text().strip() in error
            if any(word in error for word in ('AddressSanitizer', 'LeakSanitizer', 'runtime error:')):
                passed = False
            if not passed:
                print('FAIL', folder + '/' + source.name, result.returncode, repr(output), error)
                failures += 1
        except subprocess.TimeoutExpired:
            print('FAIL', folder + '/' + source.name, 'timeout')
            failures += 1
print(str(count - failures) + '/' + str(count) + ' tests passed')
sys.exit(1 if failures else 0)
