I2C         - Inter-Integrated Circuit
  Operation Symbols Legend
    S     (1 bit)   - Start condition
    P     (1 bit)   - Stop condition
    Rd/Wr (1 bit)   - Read / Write bit. Rd equals 1, Wr equals 0.
    A, NA (1 bit)   - Acknowledge (ACK) / Not Acknowledge (NACK) bit
    I     (1 bit)   - Ignored A or NA bit
    Addr  (7 bit)   - I2C 7 bit address. Note that this can be expanded to
                      get a 10 bit I2C address.
    Data  (8 bit)   - A plain data byte.

    [..]            - Data sent by I2C device, as opposed to data sent
                      by the host adapter.

DDC         - Display Data Channel
E-DDC       - Enhanced DDC
  Subset of I2C bus for bi-directional communication Host <> Display
  that allows to request and read the EDID or the DiplayID.

  Addressing
    DDC
      0xA0 / 0xA1 - primary location   (EDID)
      0xA4 / 0xA5 - secondary location (DisplayID)

      Each location allows 256 bytes of data to be accessed.
        0x00      - Word offset to access first 128 bytes
        0x80      - Word offset to access second 128 bytes

      Larger data structures up to 30K bytes, can be accessed
      using the E-DDC addressing technique.

    E-DDC
      -//-        - same locations as DDC
      0x60        - segment pointer register shared by locations
                    a 1 byte value representing offset to blocks
                    represented as 'SegP' symbol in operations

  Operations
    Basic Read:
      S Addr|Rd [A] [Data] NA P

    DDC Random Read:
      S Addr|Wr [A] WordOffset [A]
      S Addr|Rd [A] [Data] NA P

    DDC Sequential Read:
      S Addr|Wr [A] WordOffset [A]
      S Addr|Rd [A] [Data] A [Data] A ... A [Data] NA P

    E-DDC Random Read:
      S SegP|Wr [I] SegPOffset [A]
      S Addr|Wr [A] WordOffset [A]
      S Addr|Rd [A] [Data] NA P

    E-DDC Sequential Read:
      S SegP|Wr [I] SegPOffset [A]
      S Addr|Wr [A] WordOffset [A]
      S Addr|Rd [A] [Data] A [Data] A ... A [Data] NA P

  Possible operating scheme:
    1) Read at 0xA0
    2) Validate received data using checksum
    3) IF   data is not valid
       THEN retry or exit
    4) Parse data to determine if it is EDID or DisplayID
    5) IF   EDID data
       THEN maybe read at 0xA4 for DisplayID
    6) PROFIT

  E-DDC basic operation to access EDID:
    1) read 128 bytes at location 0xA0 and segment pointer 0x00
    2) IF   no valid response
       THEN display does not support EDID
    3) IF   extension flag is not equal to zero
       THEN EDID extension block(-s) of 128 bytes can
            be read at subsequent segments and locations

  E-DDC basic operation to access DisplayID
    1) read 128 bytes at location 0xA0 or 0xA4 and segment pointer 0x00
    2) IF   no valid response
       THEN display does not support DisplayID
    3) IF   length of DisplayID structure greater then 256 bytes
       THEN read remainder of the structure using appropriate
            segment pointer register entries

DDC/CI      - DDC Command Interface
  Extensison to E-DDC that allows MCCS VCP codes and
  associated data to be sent to or received from a display.

EDID        - Extended Display Identification Data
E-EDID      - Enhanced EDID
  128 byte structure containing the display identity and
  basic specifications, and a number of 128 byte extensions.

DisplayID   - Display Identification
  Vairable length blocks describing display identity and
  basic specifications.

MCCS        - Monitor Command and Control Set



