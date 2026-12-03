fieldTypes = 'f0123678459ebgchijkaxlmnopqrstuvwByzADECd'

# Map each character to its integer index (dictionary comprehension works in Python 3.13)
char_to_index = {char: i for i, char in enumerate(fieldTypes)}

tileString = input()

# Look up each character's index, convert to string, and join with commas
result = ",".join(str(char_to_index[c]) for c in tileString)
print(result)