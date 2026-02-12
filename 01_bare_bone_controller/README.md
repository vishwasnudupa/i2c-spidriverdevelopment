# Module 1: Bare-Bone Controller Driver

## 1. Overview
In this module, we strip away the layers of the Linux I2C subsystem and focus on the fundamental task of a device driver: **providing a software interface to hardware registers**.

Most I2C/SPI controllers in modern SoCs are **MMIO (Memory-Mapped I/O)** devices. This means they are controlled by writing to specific physical memory addresses.

### Visualizing MMIO
Instead of special "I/O Instructions", the CPU writes to a magic address range. The Memory Controller routes these writes to the I2C IP block instead of RAM.

```mermaid
block-beta
    columns 3
    block:CPU
        cpu["CPU Core"]
    end
    space
    block:RAM
        ram["System RAM (0x0000_0000 - 0x7FFF_FFFF)"]
    end

    space
    block:Bus
        bus["System Bus / Interconnect"]
    end
    space

    block:I2C
        i2c["I2C Controller Registers (0x8000_0000)"]
    end
    
    cpu --> bus
    bus --> ram
    bus --> i2c
```

## 2. Theory: The "Registers"
In our simulated hardware (`dumb_i2c.c`), we have defined the following register map:

| Offset | Name | R/W | Description |
| :--- | :--- | :--- | :--- |
| `0x00` | `REG_CTRL` | R/W | **Control**. Bit 0=Enable, Bit 1=Start, Bit 2=Stop. |
| `0x04` | `REG_STATUS`| R | **Status**. Bit 0=Busy, Bit 1=ACK. |
| `0x08` | `REG_TX` | W | **Transmit Data**. |
| `0x0C` | `REG_RX` | R | **Receive Data**. |

### Bit Manipulation Diagram
When you write to `REG_CTRL`, you often want to set just **one bit** (e.g., START) without disabling the controller.

```mermaid
graph LR
    A[Current Value: 0000 0001 (Enabled)] --> B(OR Operation: | 0000 0010)
    B --> C[New Value: 0000 0011 (Enabled + Start)]
    C --> D[Write to Register 0x00]
```

## 3. How the Code Works
This is a standard Linux Character Driver.
- **User Space** sees a file: `/dev/dumb_i2c`.
- **Kernel Space** sees a struct: `file_operations`.

```mermaid
sequenceDiagram
    participant User as User App (echo/dd)
    participant VFS as Virtual File System
    participant Driver as dumb_i2c Driver
    participant Sim as Simulated HW

    User->>VFS: write("/dev/dumb_i2c", data)
    VFS->>Driver: dumb_i2c_write(file, data)
    Driver->>Sim: Update registers[] array
    Driver->>Sim: Check CTRL register bits
    alt START bit set
        Sim-->>Driver: Set STATUS_BUSY
        Note right of Sim: Simulate Bus Activity
    end
    Driver-->>VFS: return success
    VFS-->>User: return bytes_written
```

## 4. Compile and Run
1.  **Compile**:
    ```bash
    make
    ```
2.  **Load the Module**:
    ```bash
    sudo insmod dumb_i2c.ko
    ```
3.  **Interact**:
    ```bash
    # Write 0x55 to TX Register (Offset 8)
    echo -ne '\x55' | sudo dd of=/dev/dumb_i2c bs=1 seek=8 count=1
    
    # Trigger START (Offset 0, Value 3 = Enable|Start)
    echo -ne '\x03' | sudo dd of=/dev/dumb_i2c bs=1 seek=0 count=1
    ```

## 5. Exercises
1.  **Modify `dumb_i2c.c`**: Add a new register `REG_LED` at offset `0x20`.
2.  **Blocking Read**: Implementing a `read` that sleeps until `BUSY` clears.
