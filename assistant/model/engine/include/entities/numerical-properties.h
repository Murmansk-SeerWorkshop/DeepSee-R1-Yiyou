#ifndef NUMERICAL_PROPERTIES_H
#define NUMERICAL_PROPERTIES_H

#include <stdexcept>

enum class NumericalPropertyIndex {
    PHYSICAL_ATTACK = 0,
    SPECIAL_ATTACK = 1,
    DEFENSE = 2,
    SPECIAL_DEFENSE = 3,
    SPEED = 4,
    HP = 5
};

 
class numerical_properties
{
 
public:
     
     
     
     
     
     
    mutable int arr[6] = {0};    
    numerical_properties();
    ~numerical_properties();
    int & operator[](NumericalPropertyIndex i)const {
        int index = static_cast<int>(i);
        if (index < 0 || index >= 6) {
            throw std::out_of_range("Index out of range");
        }
        return arr[index];
    }
};

#endif  