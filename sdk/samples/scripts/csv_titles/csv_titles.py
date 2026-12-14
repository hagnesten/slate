import slate

def cells(line):
    out = []
    current = ""
    quoted = False
    for letter in line:
        if letter == '"':
            quoted = not quoted
        elif letter == "," and not quoted:
            out.append(current.strip())
            current = ""
        else:
            current += letter
    out.append(current.strip())
    return out

text = slate.file_read_text(path=args["path"])["text"]
rows = [cells(line) for line in text.split("\n") if line.strip()]
size = float(args.get("size") or 64)
made = 0

for number, row in enumerate(rows[1:]):
    start, end, words = float(row[0]), float(row[1]), row[2]
    name = f"Title {number + 1}"
    slate.layer_add_text(name=name, text=words, size=size, color="#ffffff")
    slate.layer_set({"layer": name, "in": start, "out": end})
    made += 1

print("imported", made, "titles")