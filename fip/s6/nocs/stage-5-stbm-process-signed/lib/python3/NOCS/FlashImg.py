
from Crypto import Random
from Crypto.Cipher import AES
from Crypto.Hash import SHA256

""" Object FlashImg """
class FlashImg(object):

    #
    # Constant
    #

    __TBL_OFFSETS__ = {
        'dv-root-cert'  : 0x5680,
        'blob-bl2e'     : 266 * 1024,
    }
    __TBL_OFFSETS__['dv-lvl1-cert']      = __TBL_OFFSETS__['dv-root-cert'] + 0x580
    __TBL_OFFSETS__['ext-start-params']  = __TBL_OFFSETS__['dv-root-cert'] + 0xc80
    __TBL_OFFSETS__['sz-scs-total-area'] = __TBL_OFFSETS__['ext-start-params'] + 0x40
    __TBL_OFFSETS__['dv-lvl2-cert']      = __TBL_OFFSETS__['ext-start-params'] + 0x80

    _BLOB_BL2E_SIZE_A = 116912
    _TOTAL_AREA_SIZE_A = 0x0005f0b0

    _SIZE_BB1ST = 251360

    #
    # Initialization
    #

    def __init__(self, fname):
        self._fpk = None

        buf = None
        with open(fname, 'rb') as fin:
            buf = fin.read()
        assert buf is not None
        self._buf= bytearray(buf)

        self._process_flashimg()

    #
    # Functions
    #

    def _update_buf(self, offset, data):
        length = len(data)
        assert type(data) is bytes
        assert (offset + length) < len(self._buf)

        self._buf[offset:offset + length] = data

    def _update_checksum(data):
        length = len(data)
        dgst = SHA256.new(data[:length - 32])
        data = data[:len(data) - 32]
        data += dgst.digest()
        assert len(data) == length
        return data

    def _process_flashimg(self):
        # Fill nonce for Device Level-1/2 PubRSA Key
        obj_rand = Random.new()

        self._update_buf(self.getOffset('dv-lvl1-cert') + 0x10, obj_rand.read(16))
        self._update_buf(self.getOffset('dv-lvl2-cert') + 0x10, obj_rand.read(16))

        # Figure out size of BL2E
        self._sz_total_area = int.from_bytes(self._buf[self.getOffset('sz-scs-total-area'):][:4], byteorder='little')
        #print(sz_total_area)
        self._sz_blob_bl2e  = type(self)._BLOB_BL2E_SIZE_A
        self._sz_blob_bl2e += (self._sz_total_area - type(self)._TOTAL_AREA_SIZE_A)
        #print(sz_blob_bl2e)
        self._sz_bl2e_payload = self._sz_blob_bl2e - type(self)._BLOB_BL2E_SIZE_A + 96 * 1024
        #print(sz_bl2e_payload)

        if self._sz_bl2e_payload == 96 * 1024:
            pass
        elif self._sz_bl2e_payload == 128 * 1024:
            pass
        elif self._sz_bl2e_payload == 256 * 1024:
            pass
        elif self._sz_bl2e_payload == 1024 * 1024:
            pass
        else:
            assert False

    def _encrypt_bl2e(self):
            if self._buf[self.getOffset('ext-start-params') + 0x1F] & 0x80 == 0:
                return

            offset = self.getOffset('blob-bl2e') + 8192
            length = 16 + self._sz_bl2e_payload + 16

            buf = bytes(self._buf[offset:offset + length])
            cipher = AES.new(self._fpk, AES.MODE_CBC, b'\0'*16)
            buf = cipher.encrypt(buf)
            self._buf[offset:offset + length] = buf

    #
    # Methods (helper)
    #

    def getOffset(self, name):
        return type(self).__TBL_OFFSETS__[name]

    #
    # Methods
    #

    def loadFPKE(self, fname):
        with open(fname, 'rb') as fin:
            fpke = fin.read()
            assert len(fpke) == 16
            self._update_buf(self.getOffset('ext-start-params')+ 0x20, fpke)
            return
        assert False

    def setFPK(self, fname):
        assert False
        return
        with open(fname, 'rb') as fin:
            self._fpk = fin.read()
            assert len(self._fpk) == 16
            self._encrypt_bl2e()
            return
        assert False

    def extract_bb1st(self, fname):
        with open(fname, 'wb') as fout:
            fout.write(type(self)._update_checksum(self._buf[:type(self)._SIZE_BB1ST]))
            return
        assert False

    def extract_blob_bl2e(self, fname):
        with open(fname, 'wb') as fout:
            buf = self._buf[self.getOffset('blob-bl2e'):]
            fout.write(buf[:8192])
            buf = buf[8192:]

            buf = buf[:self._sz_blob_bl2e - 8192 - 4640]
            fout.write(type(self)._update_checksum(buf))
            #fout.write(b'\0' * 4640)
            return
        assert False

def new(fname):
    return FlashImg(fname)

# vim: set expandtab ai tabstop=4 shiftwidth=4 softtabstop=-1:
