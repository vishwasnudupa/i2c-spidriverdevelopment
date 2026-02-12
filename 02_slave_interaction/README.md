# Module 2: Slave Interaction Logic

## 1. Overview
In Module 1, we learned to poke registers. Now, we use that ability to implement the **I2C Protocol Logic**.
This module introduces `simple_master.c`, simulating a Master and a generic Slave (EEPROM).

## 2. The I2C State Machine
A driver cannot just send data randomly. It must follow a strict sequence of states.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> START: Request Transaction
    START --> ADDRESS: Send 7-bit Addr + R/W
    
    state "Check ACK" as ACK_ADDR
    ADDRESS --> ACK_ADDR
    
    ACK_ADDR --> DATA: ACK Received
    ACK_ADDR --> STOP: NACK (No Device)

    DATA --> DATA: More Bytes?
    DATA --> STOP: Last Byte Sent
    
    STOP --> IDLE: Release Bus
```

### Transaction Visualization
When you write a request to our driver, it mimics these electrical signals:

```mermaid
sequenceDiagram
    participant Driver
    participant Bus as I2C Bus (SDA/SCL)
    participant Slave as EEPROM (0x50)

    Note over Driver, Bus: User wants to Write 0xAB to Reg 0x10
    
    Driver->>Bus: Generate START
    Driver->>Bus: Send Address 0x50 + Write (0)
    Bus->>Slave: 0xA0 (0x50 << 1)
    Slave-->>Driver: ACK (0)
    
    Driver->>Bus: Send Data 0x10 (EEPROM Reg Ptr)
    Slave-->>Driver: ACK (0)
    
    Driver->>Bus: Send Data 0xAB (Value)
    Slave-->>Driver: ACK (0)
    
    Driver->>Bus: Generate STOP
```

## 3. Code Explanation
The driver exposes `/dev/simple_master`. You communicate using a struct:

```c
struct i2c_request {
    unsigned char addr;   // Who?
    unsigned char reg;    // Where?
    unsigned char val;    // What?
    int is_read;          // Read or Write?
};
```

### The Driver Logic
Unlike a real I2C adapter which handles bits automatically, **we emulate the logic in software**:
1.  **Parse Struct**: Extract Address, Reg, Value.
2.  **Set Internal State**: `my_eeprom.ptr = req.reg`.
3.  **Perform Transfer**: `sim_bus_write_byte()`.

## 4. How to Test
Use the simulation app logic (or write a C program as detailed in the previous version):

```bash
# 1. Build
make
# 2. Load
sudo insmod simple_master.ko
# 3. Create a test app (test_app.c) and run it
gcc test_app.c -o test_app
sudo ./test_app
```

## 5. Senior Engineer Tips
- **Bus Recovery**: Sometimes a slave crashes while holding SDA **LOW**. The Master usually sees this as "Bus Busy" forever.
- **The Fix**: Toggle SCL 9 times. This forces the slave to shift out whatever "0" bits it was stuck on, until it releases the line.

```mermaid
graph TD
    A[Detect Bus Stuck Low] --> B[Cycle SCL High/Low]
    B --> C{SDA Released?}
    C -- No --> B
    C -- Yes --> D[Generate STOP]
```
