# Module 5: Interrupts and DMA Optimization

## 1. Overview
Real hardware is SLOW compared to the CPU.
- CPU: Operates in Nanoseconds (GHz).
- I2C Bus: Operates in Microseconds (100-400 kHz).

If the CPU waits for every bit (**Polling**), it wastes millions of cycles.
**Interrupts** allow the CPU to do other work and only return when the hardware is finished.

## 2. Polling vs. Interrupts

### The Polling Way (Bad)
CPU actively checks status loop.
```mermaid
sequenceDiagram
    participant CPU
    participant HW as I2C Hardware
    
    CPU->>HW: Start Transaction
    loop Every 1us
        CPU->>HW: Are you done?
        HW-->>CPU: No
    end
    HW-->>CPU: Yes!
    CPU->>HW: Send Next Byte
```

### The Interrupt Way (Good)
CPU sleeps (`wait_for_completion`). Hardware wakes it up (`IRQ`).
```mermaid
sequenceDiagram
    participant CPU
    participant Sched as Scheduler
    participant HW as I2C Hardware
    
    CPU->>HW: Start Transaction (Enable Interrupts)
    CPU->>Sched: I am going to sleep (TASK_INTERRUPTIBLE)
    Note over CPU: CPU runs other processes (Browser, UI, SSH)
    
    Note right of HW: 10ms Later...
    HW->>CPU: INTERRUPT! (Hardware Line High)
    CPU->>HW: ISR: Acknowledge IRQ
    CPU->>Sched: Wake up Driver Thread
    
    Sched->>CPU: Resume Driver
    CPU->>HW: Send Next Byte
```

## 3. The Code: `completion` mechanism
We use Linux kernel's `struct completion`.

1.  **Driver Thread**: `wait_for_completion_timeout(&done)`
    - Puts thread on wait queue.
    - Sets state to Sleeping.
    - Calls scheduler.
2.  **ISR (Interrupt Handler)**: `complete(&done)`
    - Sets thread state to Running.
    - Moves thread to Run Queue.

## 4. DMA (Direct Memory Access)
DMA takes it one step further. The CPU doesn't even handle each byte.

```mermaid
graph LR
    RAM[System RAM]
    DMA[DMA Controller]
    I2C[I2C Controller]
    
    subgraph "CPU Action"
        CPU[CPU Configures DMA]
    end
    
    CPU -.-> DMA
    RAM == Data Flow ==>> DMA
    DMA == Data Flow ==>> I2C
    
    I2C -- IRQ (Only when ALL bytes done) --> CPU
```

## 5. Senior Engineer Tips
- **Top Half (Hard IRQ)**: The ISR (`sim_isr_callback`) runs with interrupts disabled on that core. keep it FAST.
- **Bottom Half (Soft IRQ)**: If you need to do complex processing (like parsing the I2C data), schedule a `tasklet` or `workqueue` from the ISR.
- **Race Conditions**: What if the IRQ fires *before* you go to sleep? `wait_for_completion` handles this correctly (it checks the done flag before sleeping), but manual `sleep_on` (deprecated) implementations often had this bug.
