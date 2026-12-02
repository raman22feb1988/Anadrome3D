import sys

s = 'AAAAAAAAABBCCDDDDEEEEEEEEEEEEFFGGGHHIIIIIIIIIJKLLLLMMNNNNNNOOOOOOOOPPQRRRRRRSSSSTTTTTTUUUUVVWWXYYZ??'

def next(n):
    n = (n * 3877 + 29573) % 139968
    return n

def draw(t):
    t = next(next(next(t)))
    l = list(s)
    m = []
    while len(l) > 0:
        k = t % len(l)
        m.append(l[k])
        del l[k]
        t = next(t)
    return ''.join(m)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: python {sys.argv[0]} <t>")
        sys.exit(1)
    t = int(sys.argv[1])
    print(draw(t))