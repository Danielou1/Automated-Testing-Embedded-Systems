#ifndef UNITY_HOOKS_H
#define UNITY_HOOKS_H

void unity_set_hooks(void (*setUpFn)(void), void (*tearDownFn)(void));

#endif 