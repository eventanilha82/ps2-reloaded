"""Original table-driven EE/DMA/VIF program; expected observations stay separate."""
import struct
from synthetic import instruction as ins, make_elf
from ee_fixture import DONE, ENTRY

MAILBOX = 0x200000
SLOT_BYTES = 288
TABLE = 0x104000
PACKETS = 0x110000
READS = 0x140000
SOURCE = 0x1C0000
UNPACK_INPUTS = [
    ('S8(signExtend)', 0x62, False, [0x88]),
    ('S8(zeroExtend)', 0x62, True, [0x88]),
    ('S16(signExtend)', 0x61, False, [0x8888]),
    ('S16(zeroExtend)', 0x61, True, [0x8888]),
    ('S32', 0x60, False, [0x88888888]),
    ('V2-8(signExtend)', 0x66, False, [0x9988]),
    ('V2-8(zeroExtend)', 0x66, True, [0x9988]),
    ('V2-16(signExtend)', 0x65, False, [0x99998888]),
    ('V2-16(zeroExtend)', 0x65, True, [0x99998888]),
    ('V2-32', 0x64, False, [0x88888888, 0x99999999]),
    ('V3-8(signExtend)', 0x6A, False, [0xAA9988]),
    ('V3-8(zeroExtend)', 0x6A, True, [0xAA9988]),
    ('V3-16(signExtend)', 0x69, False, [0x99998888, 0xAAAA]),
    ('V3-16(zeroExtend)', 0x69, True, [0x99998888, 0xAAAA]),
    ('V3-32', 0x68, False, [0x88888888, 0x99999999, 0xAAAAAAAA]),
    ('V4-8(signExtend)', 0x6E, False, [0xBBAA9988]),
    ('V4-8(zeroExtend)', 0x6E, True, [0xBBAA9988]),
    ('V4-16(signExtend)', 0x6D, False, [0x99998888, 0xBBBBAAAA]),
    ('V4-16(zeroExtend)', 0x6D, True, [0x99998888, 0xBBBBAAAA]),
    ('V4-32', 0x6C, False, [0x88888888, 0x99999999, 0xAAAAAAAA, 0xBBBBBBBB]),
    ('V4-5', 0x6F, False, [0xFFFF]),
]


def fixture():
    words, labels, branches = [], {}, []
    def emit(*ops): words.extend(ops)
    def literal(reg, value): emit(ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value))
    def label(name):
        assert name not in labels
        labels[name] = len(words)
    def branch(op, rs, rt, target):
        branches.append((len(words), op, rs, rt, target)); emit(0, 0)
    def rtype(rs, rt, rd, function): return (rs << 21) | (rt << 16) | (rd << 11) | function

    cases, inputs = [], []
    def case(unit, name, group, packets, reads, clear_qwords=64, clear_value=0):
        vu = 0x11004000 + unit * 0x8000
        vif = 0x10003800 + unit * 0x400
        cases.append({'name':f'vif{unit}-{name}', 'group':group,
                      'offset':0x40 + len(cases) * SLOT_BYTES, 'bytes_written':4 * (1 + len(reads))})
        inputs.append((unit, vif, vu, packets, reads, clear_qwords * 4, clear_value))

    for unit in range(2):
        vu, vif = 0x11004000 + unit * 0x8000, 0x10003800 + unit * 0x400
        for name, op, unsigned, values in UNPACK_INPUTS:
            payload = values + [0] * (4-len(values))
            case(unit, 'unpack-'+name, 'unpack', [[0x01000404, (op<<24)|(1<<16)|(int(unsigned)<<14), *payload, 0, 0]],
                 [(vu + j*4, 0xFFFFFFFF) for j in range(4)], 1, 0xFFFFFFFF)
        case(unit, 'unpack-Set 4096 bytes UNPACK', 'unpack',
             [[0x31000000, 0xFFEEDDCC, 0xBBAA9988, 0x77665544, 0x33221100,
               0x20000000, 0xAAAAAAAA, 0x01000001, 0x72000000] + [0]*7],
             [(vu + j*4, 0xFFFFFFFF) for j in [0,1,1022,1023]], 256, 0xFFFFFFFF)
        for num in [1,255,256]:
            case(unit, f'pending-{num}', 'pending', [[0,0,0x01000404,0x62000000|((num&255)<<16)]],
                 [(vif,3),(vif+0x80,0xFFFFFFFF),(vif+0x60,0xFFFFFFFF)], 1)

    for unit in range(2):
        vu, vif = 0x11004000 + unit * 0x8000, 0x10003800 + unit * 0x400
        for mode in range(4):
            for masked in [False,True]:
                packet=[0,0,0x01000404,0x30000000,*([0x1000]*4),0x20000000,
                        0x40100401 if masked else 0,0x05000000|mode,
                        0x6C040000|(int(masked)<<28),*range(16)]
                case(unit,f'mode-{mode}-'+('masked' if masked else 'plain'),'mode',[packet],
                     [(vu+j*4,0xFFFFFFFF) for j in range(16)]+
                     [(vif+0x100+j*16,0xFFFFFFFF) for j in range(4)]+[(vif+0x50,0xFFFFFFFF)],4)

    cycles=[(cl,wl) for cl in range(9) for wl in range(9)]
    cycles += [(cl,wl) for cl in range(251,256) for wl in range(9)]
    cycles += [(cl,wl) for cl in range(9) for wl in range(251,256)]
    for unit in range(2):
        vu, vif = 0x11004000 + unit * 0x8000, 0x10003800 + unit * 0x400
        for form, choices in [('normal',cycles),('truncated',[(cl,wl) for cl in range(9) for wl in range(9)])]:
            for cl,wl in choices:
                packet=[0,0x01000000|(wl<<8)|cl,0x20000000,0xAAAAAAAA,
                        0,0,0,0x31000000,1,2,3,4,0,0,0,0x7C080000,*range(32)]
                packets=[packet] if form=='normal' else [packet[:32],packet[32:]]
                case(unit,f'cycle-{form}-{cl}-{wl}','cycle',packets,
                     [(vif+0x40,0xFFFFFFFF)]+[(vu+j*16,0xFFFFFFFF) for j in range(64)])
    assert len(cases)==570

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
    packet_at,read_at=PACKETS,READS
    for index,(unit,vif,vu,packets,reads,clear_words,clear_value) in enumerate(inputs):
        assert all(p and len(p)%4==0 and len(p)<=48 for p in packets)
        descriptor=[vif,0x10008000+unit*0x1000,vu,clear_words,clear_value,len(packets)]
        for packet in packets:
            descriptor += [packet_at,len(packet)];put(packet_at,packet);packet_at+=len(packet)*4
        descriptor += [0]*(10-len(descriptor));descriptor += [len(reads),read_at,MAILBOX+cases[index]['offset'],0,0,0]
        assert len(descriptor)==16 and 4*(1+len(reads))<=SLOT_BYTES
        put(TABLE+index*64,descriptor)
        put(read_at,[value for pair in reads for value in pair]);read_at+=len(reads)*8
    assert TABLE+len(cases)*64<=PACKETS and packet_at<=READS and read_at<=SOURCE
    at=0x100+MAILBOX-ENTRY;data[at:at+length]=b'\xA5'*length
    struct.pack_into('<4I',data,at,0,1,len(cases),len(words))
    return data,{'entry':ENTRY,'mailbox':MAILBOX,'bytes':length,'done':DONE,'words':len(words),'cases':cases}


def expected_mailbox(frozen, layout):
    """Expand frozen words/signatures, never execute a VIF model."""
    observations=frozen['observations'];assert len(observations)==len(layout['cases'])
    result=bytearray(b'\xA5'*layout['bytes'])
    struct.pack_into('<4I',result,0,DONE,1,len(layout['cases']),layout['words'])
    struct.pack_into('<I',result,16,0)  # bounded-DMA timeout accumulator, own contract
    for case, record in zip(layout['cases'],observations):
        assert case['name']==record['case'],(case['name'],record['case'])
        if record['family']=='cycle':
            assert len(record['first_lane_signature'])==64
            values=[int(record['cycle'],16)]+[int(ch,16) for ch in record['first_lane_signature']]
        else:values=[int(x,16) for x in record['words']]
        values=[record.get('before_vps',0)]+values
        assert len(values)*4==case['bytes_written']
        struct.pack_into(f'<{len(values)}I',result,case['offset'],*values)
    return bytes(result)
