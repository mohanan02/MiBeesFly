## 1. Understanding of `Struct`
- Struct is a way to put all the variable together that belong to the same group

For Example: This code is definfining a point in the space with x and y value but it has not been assign to a variable yet!
```c
struct point 
{
    float x;
    float y;
};
```
So if I write

`struct point p;`

- That mean this x,y variables are assign to the 'p'
- Which mean p is an actual variable with two  component inside such as x and y

So then I can assign values to the p variables
```c
p.x = 3.0f;
p.y = 4.0f;
printf("%.1f %.1f\r\n", p.x, p.y);   // prints: 3.0 4.0
```
But everytime I will have to write `struct point a` to assign the component to `a`, for this reason `typedef` exist.

## 2. Understanding `typedef`
- `typedef` gives a nickname to an existing name 
The pattern is that

`typedef  <existing type>  <nickname>;`

```c
//For Example :
typedef float meters;
meters height = 1.75f;   // exactly the same as: float height = 1.75f;
```
- So which mean I can write `meters` instead of `float` all the time

## 3. Puting both of this to use
```c
typedef struct point {   // ← typedef  +  the existing type (the whole struct)...
    float x;
    float y;
} point_t;               // ← ...followed by the nickname
```

`point_t` is the nickname variable then I can assign value this nickname such as
```c
point_t b = 1.0f;
```
