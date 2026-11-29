program demo
    integer :: x, y
    x = 5
    y = 0
    select case (x)
    case (1)
        y = 10
    case (2)
        y = 20
    case default
        y = 0
    end select
    call print_result(y)
contains
    subroutine print_result(v)
        integer, intent(in) :: v
        print *, v
    end subroutine print_result
end program demo
