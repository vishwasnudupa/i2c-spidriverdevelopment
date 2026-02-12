# Linux I2C/SPI Driver Development Course

Welcome to the **Linux I2C/SPI Driver Development** course. This repository contains 5 progressive modules designed to take you from writing a basic register-level driver to a fully interrupt-driven, framework-compliant Linux kernel driver.

## 📚 What is I2C?

**I2C (Inter-Integrated Circuit)** is a synchronous, multi-master, multi-slave, packet-switched, single-ended, serial computer bus.

### The Physical Layer
It uses just **two wires**:
1.  **SDA (Serial Data)**: Bi-directional data line.
2.  **SCL (Serial Clock)**: Clock line (usually controlled by the Master).

Both lines are **Open-Drain**, meaning drivers can only pull the line LOW. A pull-up resistor pulls the line HIGH when no one is talking.

### The Protocol (Transactions)
A standard I2C transaction looks like this:

```mermaid
sequenceDiagram
    participant Master
    participant Slave
    
    Note over Master,Slave: Bus IDLE (SDA=1, SCL=1)
    Master->>Slave: START Condition (SDA 1->0 while SCL=1)
    Master->>Slave: 7-bit Address + R/W Bit
    Slave-->>Master: ACK (SDA=0)
    
    alt Write Transaction
        Master->>Slave: Data Byte 1
        Slave-->>Master: ACK
        Master->>Slave: Data Byte 2
        Slave-->>Master: ACK
    else Read Transaction
        Slave->>Master: Data Byte 1
        Master-->>Slave: ACK
        Slave->>Master: Data Byte 2
        Master-->>Slave: NACK (End of Read)
    end

    Master->>Slave: STOP Condition (SDA 0->1 while SCL=1)
    Note over Master,Slave: Bus IDLE
```

### Key States
1.  **START**: The Master pulls SDA LOW while SCL is HIGH. This alerts all slaves.
2.  **ADDRESS**: Master sends 7 bits for the slave ID, plus 1 bit for Read(1)/Write(0).
3.  **ACK/NACK**: The Receiver (Slave for Write, Master for Read) pulls SDA LOW (ACK) or leaves it HIGH (NACK) during the 9th clock pulse.
4.  **STOP**: Master releases SDA (LOW -> HIGH) while SCL is HIGH.

---

## 🛠 Driver vs. Hardware

One of the biggest confusions for beginners is: **"What does my driver do vs. what does the hardware do?"**

In modern SoCs (System on Chips), the **I2C Controller** (Physical IP Block) handles the messy electrical details.

### The Division of Labor

```mermaid
flowchart TD
    subgraph S["Software (Your Driver)"]
        D1[Write Address to Register]
        D2[Write Data to Register]
        D3[Set 'START' bit in Control Register]
        D4[Wait for 'DONE' Interrupt]
    end

    subgraph H["Hardware (I2C Controller IP)"]
        IP1[Generate Electrical Start Condition]
        IP2[Shift Bits out on SDA wire]
        IP3[Toggle SCL line 9 times]
        IP4[Check for ACK from Slave]
        IP5[Raise IRQ Line]
    end

    D1 --> IP2
    D2 --> IP2
    D3 --> IP1
    IP5 --> D4
```

### Your Job as a Driver Developer
You don't bit-bang GPIOs (usually). Your job is to:
1.  **Configure** the Controller (Set Clock speed, Enable it).
2.  **Feed Data** into the TX FIFO/Register.
3.  **Command** the Controller to "Go".
4.  **Wait** for the Controller to say "Finished" (via Interrupt).
5.  **Handle Errors** (NACK, Arbitration Lost).

---

## 🚀 Course Structure

This course is broken down into 5 modules. Each module adds a layer of complexity closer to the real Linux kernel standard.

| Module | Concept | What You Learn |
| :--- | :--- | :--- |
| **[01_bare_bone_controller](./01_bare_bone_controller)** | **Register Access** | How to map memory and write to "hardware" registers. |
| **[02_slave_interaction](./02_slave_interaction)** | **Protocol Logic** | Implementing the State Machine (Start -> Addr -> Data -> Stop). |
| **[03_platform_driver_dtb](./03_platform_driver_dtb)** | **Device Model** | Platform Drivers, Device Trees, and hardware probing. |
| **[04_i2c_framework](./04_i2c_framework)** | **Subsystem Integration** | Registering as an `i2c_adapter` so Linux uses your driver. |
| **[05_interrupts_dma](./05_interrupts_dma)** | **High Performance** | Replacing busy-loops with Interrupts and Wait Queues. |

---

## 🏗 Prerequisities
- A Linux environment (WSL2, VM, or Native).
- `build-essential` and kernel headers (`sudo apt install build-essential linux-headers-$(uname -r)`).
- `i2c-tools` for testing (`sudo apt install i2c-tools`).
