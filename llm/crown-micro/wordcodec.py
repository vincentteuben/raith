"""Experimental fixed-width lossless word encoding."""
def encode(data, dictionary, width):
    assert len(dictionary)==1<<width and len(set(dictionary))==len(dictionary)
    mask=(1<<width)-1
    acc=bits=0
    words=[]
    for byte in data:
        acc=(acc<<8)|byte
        bits+=8
        while bits>=width:
            bits-=width
            words.append(dictionary[(acc>>bits)&mask])
        acc&=(1<<bits)-1
    if bits:
        words.append(dictionary[(acc<<(width-bits))&mask])
    return words

def decode(words, dictionary, width, size):
    index={word:i for i,word in enumerate(dictionary)}
    assert len(words)==(size*8+width-1)//width
    acc=bits=0
    result=bytearray()
    for word in words:
        acc=(acc<<width)|index[word]
        bits+=width
        while bits>=8 and len(result)<size:
            bits-=8
            result.append((acc>>bits)&255)
        acc&=(1<<bits)-1
    assert len(result)==size and acc==0
    return bytes(result)
