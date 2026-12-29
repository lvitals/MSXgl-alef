# s_zip: Data un-compressor sample

MACHINE      = 2
TARGET       = DOS1
MODULES      = dos compress compress/lz48 compress/bitbuster compress/bitbuster2 compress/zx0 compress/pletter $(LIBS)
DISKFILES    = content/zip/data10.bin content/zip/data10.rlep content/zip/data10.zx0 content/zip/data10.z48 content/zip/data10.pck content/zip/data10.bb2 content/zip/data10.pl5
APPID        = ZP
