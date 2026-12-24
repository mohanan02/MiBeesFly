# Notes for Coding (C)

## Contents

1. [`struct`](#1-struct)
2. [`typedef`](#2-typedef)
3. [Putting them together: `typedef struct`](#3-putting-them-together-typedef-struct)

---

## 1. `struct`

A **`struct`** groups variables that belong together under one name.

### Defining the shape

This describes a point in space with an `x` and a `y` value. It is only a **blueprint**: no
variable exists yet.

```c
struct point
{
    float x;
    float y;
};
```

### Creating a variable

```c
struct point p;
```

- `p` is now a real variable.
- It holds two components inside it: `p.x` and `p.y`.

### Using the components

Use the dot `.` to reach each component:

```c
p.x = 3.0f;
p.y = 4.0f;
printf("%.1f %.1f\r\n", p.x, p.y);   // prints: 3.0 4.0
```

> [!NOTE]
> Every time I make a new point I have to write the full `struct point a;`.
> That repetition is the reason `typedef` exists.

---

## 2. `typedef`

**`typedef`** gives a nickname to a type that already exists.

### Pattern

```c
typedef  <existing type>  <nickname>;
```

### Example

```c
typedef float meters;

meters height = 1.75f;   // exactly the same as: float height = 1.75f;
```

- I can now write `meters` anywhere I would have written `float`.
- The compiler treats them as the same type; the nickname just makes the meaning clearer.

---

## 3. Putting them together: `typedef struct`

Combine both so the `struct` keyword is no longer needed:

```c
typedef struct
{
    float x;
    float y;
} point_t;

point_t a;          // no "struct" keyword needed
a.x = 3.0f;
a.y = 4.0f;
```

> [!TIP]
> The `_t` ending is a common C habit for marking a name as a type.
