
Some important NVMe registers include:
Register	Purpose
CAP	Controller capabilities
VS	Version
CC	Controller configuration
CSTS	Controller status
AQA	Admin queue attributes
ASQ	Admin submission queue address
ACQ	Admin completion queue address
Your driver needs to map the BAR before accessing these registers.

Bar register Macros 
Expression	BAR
BIT(0)	BAR0	(1<<0)
BIT(1)	BAR1	
BIT(2)	BAR2
BIT(3)	BAR3
BIT(4)	BAR4
BIT(5)	BAR5

Configuration control register 0x04
Bit mappings

0	I/O Space Enable	Allows device I/O space access
1	Memory Space Enable	Allows memory-space access to BARs
2	Bus Master Enable	Allows device to initiate PCIe transactions
3	Special Cycles	Enables response to special cycles (legacy PCI)
4	Memory Write and Invalidate	Enables legacy PCI memory-write-and-invalidate command
5	VGA Palette Snoop	Controls VGA palette snooping
6	Parity Error Response	Enables parity error response
7	Wait Cycle Control	Legacy PCI functionality
8	SERR Enable	Enables reporting of certain system errors
9	Fast Back-to-Back Enable	Legacy PCI functionality
15:10	Reserved	Reserved


Configuration Status Register 0x06
Bit mappings
Bit	Field	Meaning
0–4	Reserved	Reserved
5	Capabilities List	Indicates support for a capabilities list
6	66 MHz Capable	Legacy PCI capability
7	Fast Back-to-Back Capable	Legacy PCI capability
8	Data Parity Detected	Reports detected data parity error
9:10	DEVSEL Timing	Legacy PCI target response timing
11	Signaled Target Abort	Device signaled target abort
12	Received Target Abort	Device received target abort
13	Received Master Abort	Device received master abort
14	Signaled System Error	Device asserted SERR
15	Detected Parity Error	Parity error detected
