import "ifj25" for Ifj

class Program {

    static foo(x, y) {
        Ifj.write(x)
        y = y + __globNum
        return y
    }

    static main() {
        var stringVal
        var intVal
        var __globNum
        var funRet
        stringVal = "Ahoj svete\n"
        intVal = 5
        __globNum = 10
        funRet = foo(stringVal, intVal)
    }
}
