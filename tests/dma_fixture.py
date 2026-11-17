"""Shared original EE driver for bounded normal-DMA fixtures, with explicit reads."""
import struct
from synthetic import instruction as ins, make_elf
from ee_fixture import DONE, ENTRY

MAILBOX = 0x200000
SLOT_BYTES = 288
TABLE = 0x104000
PACKETS = 0x110000
READS = 0x140000
SOURCE = 0x1C0000


def build(cases, inputs, read_base=READS):
    words, labels, branches = [], {}, []
    def emit(*ops): words.extend(ops)
    def literal(reg, value): emit(ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value))
    def label(name):
        assert name not in labels
        labels[name] = len(words)
    def branch(op, rs, rt, target):
        branches.append((len(words), op, rs, rt, target)); emit(0, 0)
    def rtype(rs, rt, rd, function): return (rs << 21) | (rt << 16) | (rd << 11) | function

    # Registers 8/9 retain descriptor/case count; 16/17 are MMIO bases.
    # Copy packet words through an uncached alias before DMA; no cache HLE is needed.
    literal(8,TABLE); literal(9,len(cases)); literal(20,0); literal(23,SOURCE|0x20000000)
    label('case')
    emit(ins(0x23,8,16,0),ins(0x23,8,17,4),ins(0x23,8,18,8),ins(0x23,8,21,12),
         ins(0x23,8,13,16),ins(0x23,8,22,48),ins(9,0,10,1),ins(0x2B,16,10,0x10),
         ins(0x23,16,10,0),ins(0x0C,10,10,3),ins(0x2B,22,10,0))
    label('clear')
    emit(ins(0x2B,18,13,0),ins(9,18,18,4),ins(9,21,21,-1));branch(5,21,0,'clear')
    emit(ins(9,8,24,24),ins(0x23,8,25,20))
    label('packet')
    emit(ins(0x23,24,10,0),ins(0x23,24,11,4),rtype(23,0,12,0x25))
    label('copy')
    emit(ins(0x23,10,13,0),ins(0x2B,12,13,0),ins(9,10,10,4),ins(9,12,12,4),ins(9,11,11,-1));branch(5,11,0,'copy')
    emit(ins(0x23,24,14,4),(14<<16)|(14<<11)|(2<<6)|2)
    literal(13,SOURCE)
    emit(ins(0x2B,17,13,0x10),ins(0x2B,17,0,0x30),ins(0x2B,17,14,0x20))
    literal(15,0x1000E000);emit(ins(9,0,13,1),ins(0x2B,15,13,0),ins(9,0,13,0x101),ins(0x2B,17,13,0),ins(9,0,11,4096))
    label('wait')
    emit(ins(0x23,17,13,0),ins(0x0C,13,13,0x100));branch(4,13,0,'sent')
    emit(ins(9,11,11,-1));branch(5,11,0,'wait')
    label('sent')
    emit(rtype(20,13,20,0x25),ins(9,24,24,8),ins(9,25,25,-1));branch(5,25,0,'packet')
    emit(ins(0x23,8,10,44),ins(0x23,8,11,40),ins(9,22,12,4))
    label('read')
    emit(ins(0x23,10,13,0),ins(0x23,10,14,4),ins(0x23,13,15,0),rtype(15,14,15,0x24),ins(0x2B,12,15,0),
         ins(9,10,10,8),ins(9,12,12,4),ins(9,11,11,-1));branch(5,11,0,'read')
    emit(ins(9,8,8,64),ins(9,9,9,-1));branch(5,9,0,'case')
    literal(8,MAILBOX);emit(ins(0x2B,8,20,0x10));literal(9,DONE);emit(ins(0x2B,8,9,0))
    label('idle');branch(4,0,0,'idle')
    for index,op,rs,rt,target in branches:
        displacement=labels[target]-index-1;assert -32768<=displacement<32768
        words[index]=ins(op,rs,rt,displacement)
    assert 4*len(words)<TABLE-ENTRY

    length=0x40+len(cases)*SLOT_BYTES
    data=make_elf();data.extend(bytes(0x100+MAILBOX-ENTRY+length-len(data)))
    image_size=len(data)-0x100
    struct.pack_into('<8I',data,52,1,0x100,ENTRY,ENTRY,image_size,image_size,7,16)
    data[0x100:]=bytes(image_size)
    def put(address, values):
        offset=0x100+address-ENTRY;struct.pack_into(f'<{len(values)}I',data,offset,*values)
    put(ENTRY,words)
    packet_at,read_at=PACKETS,read_base
    for index,(unit,vif,vu,packets,reads,clear_words,clear_value) in enumerate(inputs):
        assert all(p and len(p)%4==0 and len(p)<=4096 for p in packets)
        descriptor=[vif,0x10008000+unit*0x1000,vu,clear_words,clear_value,len(packets)]
        for packet in packets:
            descriptor += [packet_at,len(packet)];put(packet_at,packet);packet_at+=len(packet)*4
        descriptor += [0]*(10-len(descriptor));descriptor += [len(reads),read_at,MAILBOX+cases[index]['offset'],0,0,0]
        assert len(descriptor)==16 and 4*(1+len(reads))<=SLOT_BYTES
        put(TABLE+index*64,descriptor)
        put(read_at,[value for pair in reads for value in pair]);read_at+=len(reads)*8
    assert TABLE+len(cases)*64<=PACKETS and packet_at<=read_base and read_at<=SOURCE
    at=0x100+MAILBOX-ENTRY;data[at:at+length]=b'\xA5'*length
    struct.pack_into('<4I',data,at,0,1,len(cases),len(words))
    return data,{'entry':ENTRY,'mailbox':MAILBOX,'bytes':length,'done':DONE,'words':len(words),'cases':cases}
