"""Original table-driven EE/DMA/VIF program; expected observations stay separate."""
import struct
from ee_fixture import DONE
from dma_fixture import MAILBOX, SLOT_BYTES, build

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

    return build(cases, inputs)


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
