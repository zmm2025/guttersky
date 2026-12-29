#pragma once
#include "math.hpp"

namespace gs {

// Bone lengths and hinge frames are shared by the stride, the planted
// contacts and the motions that take weight off the runner's feet.
struct Anatomy {
    static constexpr float thigh=.459f,shin=.452f,humerus=.326f,forearm=.309f;
    static constexpr float sole=.094f,palm=.040f;

    struct Limb {
        V root{},joint{},end{},along{},normal{};
        V bearing=X;
        float open=1,twist=0,forefoot=0;
        // Transport the previous bend plane when a limb changes direction.
        // Projecting a nearly straight knee onto the new target can put
        // the knee on the opposite side of the hip in a single step.
        static V carry(V v,V from,V to){
            V axis=cross(from,to);
            if(len2(axis)>.0000002f)v=rotate(v,norm(axis),atan2f(len(axis),dot(from,to)));
            return norm(reject(v,to),Basis::along(to).x);
        }
        static float yaw(V from,V to,V around){
            return atan2f(dot(cross(from,to),around),dot(from,to));
        }
        void orient(V across,int side,const Limb* previous=nullptr){
            V u=norm(root-joint,Y),v=norm(joint-end,Y);
            V axis=!side?cross(v,u):cross(u,v);
            V neutral=norm(reject(across,u),Basis::along(u).x);
            V to=norm(axis,neutral);
            // The minimal rotation from the torso to the arm changes
            // branch overhead. Follow the elbow through the catch.
            axis=rotate(neutral,u,yaw(neutral,to,u)*ease(.026f,.238f,len(axis)));
            if(previous){
                V before=carry(previous->bearing,norm(previous->root-previous->joint,Y),u);
                axis=rotate(before,u,std::clamp(yaw(before,axis,u),-.205f,.205f));
            }
            bearing=axis;
            if(side){
                V lower=carry(axis,u,v);
                V hand=carry(normal*float(side),-along,v);
                float goal=yaw(lower,hand,v);
                if(previous){
                    float d=goal-previous->twist;
                    goal=previous->twist+std::clamp(d,-.203f,.203f);
                }
                twist=std::clamp(goal,-1.832f,1.832f);
            }
        }
        void aim(V direction,V back){
            along=norm(direction,along);
            normal=norm(reject(back,along),Basis::along(along).y);
        }
        void toward(V p,V direction,V back,float weight){
            end=lerp(end,p,weight);
            aim(lerp(along,direction,weight),lerp(normal,back,weight));
        }
        // The elbow may move as it clears a ledge after the hand was
        // planted. Pivot the fingers on the palm before asking the two
        // forearm bones to take up the remaining twist.
        float pronation(float side)const{
            V v=norm(joint-end,Y);
            V hinge=norm(cross(root-joint,v),bearing);
            return side*yaw(hinge,carry(normal*side,-along,v),v);
        }
        bool onPalm(float side,float pressure){
            V w=norm(end-joint,along);
            float want=pronation(side);
            float shift=std::clamp(want,-1.47f,1.689f)-want;
            float lateral=dot(w,cross(along,normal));
            if(fabsf(lateral)<.397f&&shift==0)return false;
            V travel=reject(w,normal);
            float slope=-side*dot(w,normal)/(1.f+std::max(0.f,dot(w,along)));
            float yawTo=yaw(along,norm(travel,along),normal);
            float turn=shift*slope/(sq(slope)+.036f);
            float range=asinf(std::min(1.f,.392f/std::max(.001f,len(travel))));
            turn=std::clamp(turn,yawTo-range,yawTo+range);
            along=rotate(along,normal,std::clamp(turn,-.643f,.643f)*pressure);
            // Roll onto the inside of the palm on a tight grip.
            float twist=pronation(side);
            float roll=twist-std::clamp(twist,-1.574f,1.73f);
            normal=rotate(normal,along,side*pressure*std::clamp(roll,-.279f,.279f));
            return true;
        }
        // A palm can only turn so far around the forearm. Turn the
        // whole hand with the radius, retaining its flexion and swing.
        void rollHand(float side,float load,const Limb& old,bool wall){
            V v=norm(joint-end,Y);
            float want=pronation(side);
            float target=want;
            if(wall&&target<-1.773f)target+=tau;
            else if(!wall&&fabsf(target)>2.559f)target=copysignf(fabsf(target),old.twist*side);
            float goal=std::clamp(target,-1.553f,1.79f);
            float change=std::remainder(goal-want,tau)*side*(1.f-load);
            if(fabsf(change)>.0001f)aim(rotate(along,v,change),rotate(normal,v,change));
        }
        void bend(V pole,float upper,float lower){
            // Keep the hinge off the singularity at full extension.
            V d=end-root;
            float span=std::clamp(len(d),upper*.523f,upper+lower-.003f);
            end=root+norm(d,-Y)*span;
            joint=hinge(root,end,pole,upper,lower);
        }
    };
};

} // namespace gs
