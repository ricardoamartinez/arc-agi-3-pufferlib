/*
 * binding.c - PufferLib Ocean binding for arcengine
 * 
 * This file provides the interface between the C arcengine and PufferLib.
 */

#include "arcengine.h"
#include "game_loader.h"
#include <Python.h>
#include <numpy/arrayobject.h>

/*============================================================================
 * VECTORIZED ENVIRONMENT
 *============================================================================*/

typedef struct {
    ArcEnv** envs;
    int num_envs;
    
    // Batched observation buffer
    int8_t* observations;  // [num_envs, 64, 64]
    
    // Batched reward buffer
    float* rewards;
    
    // Batched done flags
    uint8_t* terminals;
    uint8_t* truncateds;
} VecArcEnv;

VecArcEnv* vec_env_create(int num_envs, const char* game_id) {
    VecArcEnv* vec = (VecArcEnv*)calloc(1, sizeof(VecArcEnv));
    if (!vec) return NULL;
    
    vec->num_envs = num_envs;
    vec->envs = (ArcEnv**)calloc(num_envs, sizeof(ArcEnv*));
    
    for (int i = 0; i < num_envs; i++) {
        vec->envs[i] = arc_env_create();
        if (game_id && strlen(game_id) > 0) {
            arc_load_game(vec->envs[i], game_id);
        }
    }
    
    // Allocate batched buffers
    vec->observations = (int8_t*)calloc(num_envs * ARC_MAX_DIMENSION * ARC_MAX_DIMENSION, sizeof(int8_t));
    vec->rewards = (float*)calloc(num_envs, sizeof(float));
    vec->terminals = (uint8_t*)calloc(num_envs, sizeof(uint8_t));
    vec->truncateds = (uint8_t*)calloc(num_envs, sizeof(uint8_t));
    
    return vec;
}

void vec_env_free(VecArcEnv* vec) {
    if (!vec) return;
    
    for (int i = 0; i < vec->num_envs; i++) {
        arc_env_free(vec->envs[i]);
    }
    free(vec->envs);
    free(vec->observations);
    free(vec->rewards);
    free(vec->terminals);
    free(vec->truncateds);
    free(vec);
}

void vec_env_reset(VecArcEnv* vec, int* seeds) {
    for (int i = 0; i < vec->num_envs; i++) {
        arc_env_reset(vec->envs[i], seeds ? seeds[i] : i);
        
        // Copy observation to batched buffer
        memcpy(&vec->observations[i * ARC_MAX_DIMENSION * ARC_MAX_DIMENSION],
               vec->envs[i]->observation,
               ARC_MAX_DIMENSION * ARC_MAX_DIMENSION);
        
        vec->rewards[i] = 0.0f;
        vec->terminals[i] = 0;
        vec->truncateds[i] = 0;
    }
}

// Fast step without rendering (for benchmarking pure game logic)
void vec_env_step_no_render(VecArcEnv* vec, int* actions) {
    for (int i = 0; i < vec->num_envs; i++) {
        if (vec->envs[i]->terminal || vec->envs[i]->truncated) {
            // Quick reset without rendering
            vec->envs[i]->step_count = 0;
            vec->envs[i]->terminal = false;
            vec->envs[i]->truncated = false;
            vec->envs[i]->reward = 0;
            game_level_reset(&vec->envs[i]->game);
        }
        
        // Minimal step - just update game state
        ARCGame* game = &vec->envs[i]->game;
        ActionInput act = {(GameAction)actions[i], 0, 0};
        game->current_action = act;
        game->action_complete = false;
        
        if (game->on_step) {
            game->on_step(game);
        }
        
        vec->envs[i]->step_count++;
        vec->envs[i]->truncated = (vec->envs[i]->step_count >= vec->envs[i]->max_steps);
        vec->envs[i]->terminal = (game->state == STATE_WIN || game->state == STATE_GAME_OVER);
        
        vec->rewards[i] = 0;
        vec->terminals[i] = vec->envs[i]->terminal ? 1 : 0;
        vec->truncateds[i] = vec->envs[i]->truncated ? 1 : 0;
    }
}

void vec_env_step(VecArcEnv* vec, int* actions, int* action_xs, int* action_ys) {
    for (int i = 0; i < vec->num_envs; i++) {
        // Auto-reset if done
        if (vec->envs[i]->terminal || vec->envs[i]->truncated) {
            arc_env_reset(vec->envs[i], vec->envs[i]->game.seed + 1);
        }
        
        arc_env_step(vec->envs[i], 
                     actions[i], 
                     action_xs ? action_xs[i] : 0,
                     action_ys ? action_ys[i] : 0);
        
        // Copy to batched buffers
        memcpy(&vec->observations[i * ARC_MAX_DIMENSION * ARC_MAX_DIMENSION],
               vec->envs[i]->observation,
               ARC_MAX_DIMENSION * ARC_MAX_DIMENSION);
        
        vec->rewards[i] = vec->envs[i]->reward;
        vec->terminals[i] = vec->envs[i]->terminal ? 1 : 0;
        vec->truncateds[i] = vec->envs[i]->truncated ? 1 : 0;
    }
}

/*============================================================================
 * PYTHON MODULE INTERFACE
 *============================================================================*/

static PyObject* py_create_envs(PyObject* self, PyObject* args, PyObject* kwargs) {
    int num_envs;
    const char* game_id = NULL;
    
    static char* kwlist[] = {"num_envs", "game_id", NULL};
    
    if (!PyArg_ParseTupleAndKeywords(args, kwargs, "i|s", kwlist, &num_envs, &game_id)) {
        return NULL;
    }
    
    VecArcEnv* vec = vec_env_create(num_envs, game_id);
    if (!vec) {
        PyErr_SetString(PyExc_MemoryError, "Failed to create environments");
        return NULL;
    }
    
    return PyLong_FromVoidPtr(vec);
}

static PyObject* py_free_envs(PyObject* self, PyObject* args) {
    PyObject* ptr_obj;
    if (!PyArg_ParseTuple(args, "O", &ptr_obj)) {
        return NULL;
    }
    
    VecArcEnv* vec = (VecArcEnv*)PyLong_AsVoidPtr(ptr_obj);
    vec_env_free(vec);
    
    Py_RETURN_NONE;
}

static PyObject* py_reset(PyObject* self, PyObject* args) {
    PyObject* ptr_obj;
    PyObject* seeds_obj = Py_None;
    
    if (!PyArg_ParseTuple(args, "O|O", &ptr_obj, &seeds_obj)) {
        return NULL;
    }
    
    VecArcEnv* vec = (VecArcEnv*)PyLong_AsVoidPtr(ptr_obj);
    
    int* seeds = NULL;
    if (seeds_obj != Py_None) {
        PyArrayObject* seeds_arr = (PyArrayObject*)PyArray_FROM_OTF(seeds_obj, NPY_INT32, NPY_ARRAY_IN_ARRAY);
        if (seeds_arr) {
            seeds = (int*)PyArray_DATA(seeds_arr);
        }
    }
    
    vec_env_reset(vec, seeds);
    
    // Return observations as numpy array
    npy_intp dims[3] = {vec->num_envs, ARC_MAX_DIMENSION, ARC_MAX_DIMENSION};
    PyObject* obs = PyArray_SimpleNewFromData(3, dims, NPY_INT8, vec->observations);
    
    return obs;
}

static PyObject* py_step(PyObject* self, PyObject* args) {
    PyObject* ptr_obj;
    PyObject* actions_obj;
    PyObject* action_xs_obj = Py_None;
    PyObject* action_ys_obj = Py_None;
    
    if (!PyArg_ParseTuple(args, "OO|OO", &ptr_obj, &actions_obj, &action_xs_obj, &action_ys_obj)) {
        return NULL;
    }
    
    VecArcEnv* vec = (VecArcEnv*)PyLong_AsVoidPtr(ptr_obj);
    
    PyArrayObject* actions_arr = (PyArrayObject*)PyArray_FROM_OTF(actions_obj, NPY_INT32, NPY_ARRAY_IN_ARRAY);
    if (!actions_arr) return NULL;
    int* actions = (int*)PyArray_DATA(actions_arr);
    
    int* action_xs = NULL;
    int* action_ys = NULL;
    
    if (action_xs_obj != Py_None) {
        PyArrayObject* xs_arr = (PyArrayObject*)PyArray_FROM_OTF(action_xs_obj, NPY_INT32, NPY_ARRAY_IN_ARRAY);
        if (xs_arr) action_xs = (int*)PyArray_DATA(xs_arr);
    }
    if (action_ys_obj != Py_None) {
        PyArrayObject* ys_arr = (PyArrayObject*)PyArray_FROM_OTF(action_ys_obj, NPY_INT32, NPY_ARRAY_IN_ARRAY);
        if (ys_arr) action_ys = (int*)PyArray_DATA(ys_arr);
    }
    
    vec_env_step(vec, actions, action_xs, action_ys);
    
    // Return observations, rewards, terminals, truncateds
    npy_intp obs_dims[3] = {vec->num_envs, ARC_MAX_DIMENSION, ARC_MAX_DIMENSION};
    npy_intp vec_dims[1] = {vec->num_envs};
    
    PyObject* obs = PyArray_SimpleNewFromData(3, obs_dims, NPY_INT8, vec->observations);
    PyObject* rewards = PyArray_SimpleNewFromData(1, vec_dims, NPY_FLOAT32, vec->rewards);
    PyObject* terminals = PyArray_SimpleNewFromData(1, vec_dims, NPY_UINT8, vec->terminals);
    PyObject* truncateds = PyArray_SimpleNewFromData(1, vec_dims, NPY_UINT8, vec->truncateds);
    
    Py_DECREF(actions_arr);
    
    return Py_BuildValue("(OOOO)", obs, rewards, terminals, truncateds);
}

static PyObject* py_get_num_envs(PyObject* self, PyObject* args) {
    PyObject* ptr_obj;
    if (!PyArg_ParseTuple(args, "O", &ptr_obj)) {
        return NULL;
    }
    
    VecArcEnv* vec = (VecArcEnv*)PyLong_AsVoidPtr(ptr_obj);
    return PyLong_FromLong(vec->num_envs);
}

static PyObject* py_step_fast(PyObject* self, PyObject* args) {
    PyObject* ptr_obj;
    PyObject* actions_obj;
    
    if (!PyArg_ParseTuple(args, "OO", &ptr_obj, &actions_obj)) {
        return NULL;
    }
    
    VecArcEnv* vec = (VecArcEnv*)PyLong_AsVoidPtr(ptr_obj);
    
    PyArrayObject* actions_arr = (PyArrayObject*)PyArray_FROM_OTF(actions_obj, NPY_INT32, NPY_ARRAY_IN_ARRAY);
    if (!actions_arr) return NULL;
    int* actions = (int*)PyArray_DATA(actions_arr);
    
    vec_env_step_no_render(vec, actions);
    
    npy_intp vec_dims[1] = {vec->num_envs};
    PyObject* rewards = PyArray_SimpleNewFromData(1, vec_dims, NPY_FLOAT32, vec->rewards);
    PyObject* terminals = PyArray_SimpleNewFromData(1, vec_dims, NPY_UINT8, vec->terminals);
    PyObject* truncateds = PyArray_SimpleNewFromData(1, vec_dims, NPY_UINT8, vec->truncateds);
    
    Py_DECREF(actions_arr);
    
    return Py_BuildValue("(OOO)", rewards, terminals, truncateds);
}

static PyMethodDef ArcEngineMethods[] = {
    {"create_envs", (PyCFunction)py_create_envs, METH_VARARGS | METH_KEYWORDS, "Create vectorized environments"},
    {"free_envs", py_free_envs, METH_VARARGS, "Free vectorized environments"},
    {"reset", py_reset, METH_VARARGS, "Reset environments"},
    {"step", py_step, METH_VARARGS, "Step environments"},
    {"step_fast", py_step_fast, METH_VARARGS, "Step without rendering (game logic only)"},
    {"get_num_envs", py_get_num_envs, METH_VARARGS, "Get number of environments"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef arcengine_module = {
    PyModuleDef_HEAD_INIT,
    "arcengine_c",
    "C implementation of ARC-AGI arcengine for PufferLib",
    -1,
    ArcEngineMethods
};

PyMODINIT_FUNC PyInit_arcengine_c(void) {
    import_array();
    return PyModule_Create(&arcengine_module);
}
