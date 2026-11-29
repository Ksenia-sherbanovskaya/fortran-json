program main
    integer :: i, s
    s = 0
    do i = 1, 10
        s = s + i
    end do
    if (s > 20) then
        s = 100
    else
        s = 0
    end if
end program main
