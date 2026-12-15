#ifndef ARDUINO_RUNTIME_H
#define ARDUINO_RUNTIME_H

#ifdef __cplusplus
extern "C"
{
#endif // __cplusplus

    void arduino_task_init(void);
    void arduino_task_loop(void);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !ARDUINO_RUNTIME_H
